#include "browser_store.h"
#include "profile_paths.h"

#include <windows.h>

#include <algorithm>
#include <iterator>
#include <cstddef>
#include <string>
#include <utility>

namespace {
constexpr int kMaximumHistoryEntries = 500;
constexpr size_t kMaximumBookmarkEntries = 1000;

std::wstring EntryKey(int index, const wchar_t* suffix) {
  return L"entry" + std::to_wstring(index) + suffix;
}

std::wstring ReadString(const std::wstring& path, const wchar_t* section,
                        const std::wstring& key) {
  wchar_t buffer[32768]{};
  GetPrivateProfileStringW(section, key.c_str(), L"", buffer,
                           static_cast<DWORD>(std::size(buffer)), path.c_str());
  return buffer;
}
}

BrowserStore::BrowserStore() {
  BrowserCtrl::Profile::ProfilePaths paths;
  if (!BrowserCtrl::Profile::CreateProfilePaths(paths)) return;
  profile_path_ = std::move(paths.profile_file);
  cache_path_ = std::move(paths.cache_directory);
  adblock_rules_path_ = paths.root_directory + L"\\adblock-rules.txt";
  password_vault_path_ = paths.root_directory + L"\\password-vault.bin";
  settings_path_ = paths.root_directory + L"\\settings.ini";
}
std::wstring BrowserStore::GetCachePath() const {
  return cache_path_;
}

std::wstring BrowserStore::GetAdBlockRulesPath() const {
  return adblock_rules_path_;
}

std::wstring BrowserStore::GetPasswordVaultPath() const {
  return password_vault_path_;
}

std::wstring BrowserStore::GetSettingsPath() const {
  return settings_path_;
}

void BrowserStore::WriteEntry(const wchar_t* section, int index,
                              const BrowserEntry& entry) {
  if (profile_path_.empty()) return;
  const auto url_key = EntryKey(index, L"_url");
  const auto title_key = EntryKey(index, L"_title");
  WritePrivateProfileStringW(section, url_key.c_str(), entry.url.c_str(),
                             profile_path_.c_str());
  WritePrivateProfileStringW(section, title_key.c_str(), entry.title.c_str(),
                             profile_path_.c_str());
}

std::vector<BrowserEntry> BrowserStore::ReadEntries(const wchar_t* section,
                                                    int limit) const {
  std::vector<BrowserEntry> entries;
  if (profile_path_.empty()) return entries;
  const int count = std::clamp(
      static_cast<int>(GetPrivateProfileIntW(section, L"count", 0,
                                               profile_path_.c_str())),
      0, limit);
  entries.reserve(count);
  for (int i = 0; i < count; ++i) {
    BrowserEntry entry;
    entry.url = ReadString(profile_path_, section, EntryKey(i, L"_url"));
    entry.title = ReadString(profile_path_, section, EntryKey(i, L"_title"));
    if (!entry.url.empty()) entries.push_back(std::move(entry));
  }
  return entries;
}

void BrowserStore::AddBookmark(const std::wstring& url,
                               const std::wstring& title) {
  if (url.empty() || profile_path_.empty()) return;
  auto entries = GetBookmarks();
  auto existing = std::find_if(entries.begin(), entries.end(),
      [&url](const BrowserEntry& item) { return item.url == url; });
  if (existing != entries.end()) {
    existing->title = title;
  } else {
    entries.push_back({title, url});
  }

  // Keep the persisted count within the same limit used by GetBookmarks().
  // Otherwise bookmarks beyond the read limit become invisible on restart.
  if (entries.size() > kMaximumBookmarkEntries) {
    entries.erase(entries.begin(),
                  entries.begin() + static_cast<std::ptrdiff_t>(
                      entries.size() - kMaximumBookmarkEntries));
  }

  WritePrivateProfileStringW(L"Bookmarks", L"count",
      std::to_wstring(entries.size()).c_str(), profile_path_.c_str());
  for (size_t i = 0; i < entries.size(); ++i) {
    WriteEntry(L"Bookmarks", static_cast<int>(i), entries[i]);
  }
}

std::vector<BrowserEntry> BrowserStore::GetBookmarks() const {
  return ReadEntries(L"Bookmarks", 1000);
}

void BrowserStore::AddHistory(const std::wstring& url,
                              const std::wstring& title) {
  if (url.empty() || profile_path_.empty() ||
      url == L"about:blank" || url.rfind(L"chrome:", 0) == 0) return;
  auto entries = GetHistory(kMaximumHistoryEntries);

  // A revisit should become the newest history entry rather than leaving
  // duplicate URLs scattered through the history list.
  auto existing = std::find_if(entries.begin(), entries.end(),
      [&url](const BrowserEntry& item) { return item.url == url; });
  if (existing != entries.end()) {
    existing->title = title;
    if (std::next(existing) != entries.end()) {
      BrowserEntry updated = std::move(*existing);
      entries.erase(existing);
      entries.push_back(std::move(updated));
    }
  } else {
    entries.push_back({title, url});
  }

  if (entries.size() > kMaximumHistoryEntries) {
    entries.erase(entries.begin(),
                  entries.begin() + (entries.size() - kMaximumHistoryEntries));
  }
  WritePrivateProfileStringW(L"History", L"count",
      std::to_wstring(entries.size()).c_str(), profile_path_.c_str());
  for (size_t i = 0; i < entries.size(); ++i) {
    WriteEntry(L"History", static_cast<int>(i), entries[i]);
  }
}

std::vector<BrowserEntry> BrowserStore::GetHistory(int limit) const {
  auto entries = ReadEntries(L"History", kMaximumHistoryEntries);
  if (limit >= 0 && entries.size() > static_cast<size_t>(limit)) {
    entries.erase(entries.begin(),
                  entries.end() - static_cast<std::ptrdiff_t>(limit));
  }
  return entries;
}


void BrowserStore::SaveSession(const std::vector<BrowserEntry>& tabs) {
  if (profile_path_.empty()) return;
  const size_t count = std::min<size_t>(tabs.size(), 50);
  WritePrivateProfileStringW(L"Session", L"count",
      std::to_wstring(count).c_str(), profile_path_.c_str());
  for (size_t i = 0; i < count; ++i) {
    WriteEntry(L"Session", static_cast<int>(i), tabs[i]);
  }
}

std::vector<BrowserEntry> BrowserStore::GetSession() const {
  return ReadEntries(L"Session", 50);
}

void BrowserStore::AddDownload(const BrowserDownloadEntry& download) {
  if (profile_path_.empty() || download.full_path.empty()) return;
  auto entries = GetDownloads(100);
  auto existing = std::find_if(entries.begin(), entries.end(),
      [&download](const BrowserDownloadEntry& item) {
        return item.full_path == download.full_path && item.url == download.url;
      });
  if (existing != entries.end()) {
    *existing = download;
  } else {
    entries.insert(entries.begin(), download);
  }
  if (entries.size() > 100) entries.resize(100);

  WritePrivateProfileStringW(L"Downloads", L"count",
      std::to_wstring(entries.size()).c_str(), profile_path_.c_str());
  for (size_t i = 0; i < entries.size(); ++i) {
    const std::wstring prefix = L"entry" + std::to_wstring(i);
    const std::wstring name_key = prefix + L"_name";
    const std::wstring path_key = prefix + L"_path";
    const std::wstring url_key = prefix + L"_url";
    WritePrivateProfileStringW(L"Downloads", name_key.c_str(),
        entries[i].file_name.c_str(), profile_path_.c_str());
    WritePrivateProfileStringW(L"Downloads", path_key.c_str(),
        entries[i].full_path.c_str(), profile_path_.c_str());
    WritePrivateProfileStringW(L"Downloads", url_key.c_str(),
        entries[i].url.c_str(), profile_path_.c_str());
  }
}

std::vector<BrowserDownloadEntry> BrowserStore::GetDownloads(int limit) const {
  std::vector<BrowserDownloadEntry> entries;
  if (profile_path_.empty() || limit <= 0) return entries;
  const int count = std::clamp(
      static_cast<int>(GetPrivateProfileIntW(L"Downloads", L"count", 0,
                                               profile_path_.c_str())),
      0, std::min(limit, 100));
  entries.reserve(count);
  for (int i = 0; i < count; ++i) {
    const std::wstring prefix = L"entry" + std::to_wstring(i);
    BrowserDownloadEntry entry;
    entry.file_name = ReadString(profile_path_, L"Downloads", prefix + L"_name");
    entry.full_path = ReadString(profile_path_, L"Downloads", prefix + L"_path");
    entry.url = ReadString(profile_path_, L"Downloads", prefix + L"_url");
    if (!entry.full_path.empty()) entries.push_back(std::move(entry));
  }
  return entries;
}

void BrowserStore::ClearDownloads() {
  if (profile_path_.empty()) return;
  WritePrivateProfileStringW(L"Downloads", L"count", L"0", profile_path_.c_str());
}
