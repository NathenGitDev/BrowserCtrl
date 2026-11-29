#pragma once

#include <string>
#include <vector>

struct BrowserEntry {
  std::wstring title;
  std::wstring url;
};

class BrowserStore {
 public:
  BrowserStore();
  std::wstring GetCachePath() const;

  void AddBookmark(const std::wstring& url, const std::wstring& title);
  std::vector<BrowserEntry> GetBookmarks() const;
  void AddHistory(const std::wstring& url, const std::wstring& title);
  std::vector<BrowserEntry> GetHistory(int limit = 100) const;
  void SaveSession(const std::vector<BrowserEntry>& tabs);
  std::vector<BrowserEntry> GetSession() const;

 private:
  std::wstring profile_path_;
  std::wstring cache_path_;

  std::vector<BrowserEntry> ReadEntries(const wchar_t* section,
                                        int limit) const;
  void WriteEntry(const wchar_t* section, int index,
                  const BrowserEntry& entry);
};
