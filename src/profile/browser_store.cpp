#include "browser_store.h"

#include <windows.h>
#include <shlobj.h>

#include <algorithm>
#include <iterator>
#include <cstddef>
#include <string>
#include <utility>

namespace {
constexpr int kMaximumHistoryEntries = 500;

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
  wchar_t local_app_data[MAX_PATH]{};
  if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr,
                                 SHGFP_TYPE_CURRENT, local_app_data))) {
    std::wstring directory = local_app_data;
    directory += L"\\BrowserCtrl";
    CreateDirectoryW(directory.c_str(), nullptr);
    profile_path_ = directory + L"\\profile.ini";
    cache_path_ = directory + L"\\Cache";
    CreateDirectoryW(cache_path_.c_str(), nullptr);
  }
}

std::wstring BrowserStore::GetCachePath() const {
  return cache_path_;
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
  if (!entries.empty() && entries.back().url == url) {
    entries.back().title = title;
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
