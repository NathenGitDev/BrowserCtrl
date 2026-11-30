#include "browser_settings.h"

#include <windows.h>

#include <utility>
#include <iterator>
#include <cstddef>

namespace BrowserCtrl::Settings {
namespace {
constexpr size_t kMaximumHomePageCharacters = 2048;

bool IsSafeHomePage(const std::wstring& value) {
  if (value.empty() || value.size() > kMaximumHomePageCharacters ||
      value.find_first_of(L"\\r\\n") != std::wstring::npos) return false;
  const bool secure = value.rfind(L"https://", 0) == 0;
  const bool standard = value.rfind(L"http://", 0) == 0;
  if (!secure && !standard) return false;
  const size_t host_start = secure ? 8 : 7;
  return host_start < value.size() &&
         value[host_start] != L'/' && value[host_start] != L' ';
}
}  // namespace

BrowserSettingsStore::BrowserSettingsStore(std::wstring file_path)
    : file_path_(std::move(file_path)) {}

BrowserSettings BrowserSettingsStore::Load() const {
  BrowserSettings settings;
  if (file_path_.empty()) return settings;

  wchar_t home_page[kMaximumHomePageCharacters + 1]{};
  GetPrivateProfileStringW(L"General", L"home_page",
      settings.home_page.c_str(), home_page,
      static_cast<DWORD>(std::size(home_page)), file_path_.c_str());
  const std::wstring configured_home_page(home_page);
  if (IsSafeHomePage(configured_home_page))
    settings.home_page = configured_home_page;

  settings.restore_last_session =
      GetPrivateProfileIntW(L"Startup", L"restore_last_session", 1,
                            file_path_.c_str()) != 0;
  return settings;
}

bool BrowserSettingsStore::Save(const BrowserSettings& settings) const {
  if (file_path_.empty() || !IsSafeHomePage(settings.home_page)) return false;
  const BOOL home_saved = WritePrivateProfileStringW(
      L"General", L"home_page", settings.home_page.c_str(), file_path_.c_str());
  const BOOL startup_saved = WritePrivateProfileStringW(
      L"Startup", L"restore_last_session",
      settings.restore_last_session ? L"1" : L"0", file_path_.c_str());
  return home_saved != FALSE && startup_saved != FALSE;
}

const std::wstring& BrowserSettingsStore::GetFilePath() const {
  return file_path_;
}

}  // namespace BrowserCtrl::Settings
