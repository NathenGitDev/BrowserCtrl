#pragma once

#include <string>

namespace BrowserCtrl::Settings {

struct BrowserSettings {
  std::wstring home_page = L"https://example.com";
  bool restore_last_session = true;
};

class BrowserSettingsStore {
 public:
  explicit BrowserSettingsStore(std::wstring file_path);

  BrowserSettings Load() const;
  bool Save(const BrowserSettings& settings) const;
  const std::wstring& GetFilePath() const;

 private:
  std::wstring file_path_;
};

}  // namespace BrowserCtrl::Settings
