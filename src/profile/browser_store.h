#pragma once

#include <string>
#include <vector>

struct BrowserEntry {
  std::wstring title;
  std::wstring url;
};

struct BrowserDownloadEntry {
  std::wstring file_name;
  std::wstring full_path;
  std::wstring url;
};

class BrowserStore {
 public:
  BrowserStore();
  std::wstring GetCachePath() const;
  std::wstring GetAdBlockRulesPath() const;
  std::wstring GetPasswordVaultPath() const;
  std::wstring GetSettingsPath() const;

  void AddBookmark(const std::wstring& url, const std::wstring& title);
  std::vector<BrowserEntry> GetBookmarks() const;
  void AddHistory(const std::wstring& url, const std::wstring& title);
  std::vector<BrowserEntry> GetHistory(int limit = 100) const;
  void SaveSession(const std::vector<BrowserEntry>& tabs);
  std::vector<BrowserEntry> GetSession() const;
  void AddDownload(const BrowserDownloadEntry& download);
  std::vector<BrowserDownloadEntry> GetDownloads(int limit = 100) const;
  void ClearDownloads();

 private:
  std::wstring profile_path_;
  std::wstring cache_path_;
  std::wstring adblock_rules_path_;
  std::wstring password_vault_path_;
  std::wstring settings_path_;

  std::vector<BrowserEntry> ReadEntries(const wchar_t* section,
                                        int limit) const;
  void WriteEntry(const wchar_t* section, int index,
                  const BrowserEntry& entry);
};
