#include "settings_validation.h"

#include <cwctype>

namespace BrowserCtrl::Settings {

bool IsValidHomePage(const std::wstring& value) {
  if (value.empty() || value.size() > 2048 ||
      value.find_first_of(L"\r\n\t") != std::wstring::npos) return false;

  const bool secure = value.rfind(L"https://", 0) == 0;
  const bool standard = value.rfind(L"http://", 0) == 0;
  if (!secure && !standard) return false;

  const size_t host_start = secure ? 8 : 7;
  if (host_start >= value.size()) return false;
  const size_t host_end = value.find_first_of(L"/?#", host_start);
  const size_t host_length =
      (host_end == std::wstring::npos ? value.size() : host_end) - host_start;
  if (host_length == 0) return false;

  for (size_t i = host_start; i < host_start + host_length; ++i) {
    if (std::iswspace(value[i]) || value[i] < 0x21) return false;
  }
  return true;
}

}  // namespace BrowserCtrl::Settings
