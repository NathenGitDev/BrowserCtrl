#include "address_utils.h"

#include "include/cef_string.h"

namespace BrowserCtrl::GUI {

bool HasUriScheme(const std::wstring& value) {
  const size_t colon = value.find(L':');
  const size_t delimiter = value.find_first_of(L"/?#");
  if (colon == std::wstring::npos ||
      (delimiter != std::wstring::npos && colon > delimiter) || colon == 0) {
    return false;
  }
  if (colon + 1 < value.size() && value[colon + 1] >= L'0' &&
      value[colon + 1] <= L'9') {
    bool port_only = true;
    for (size_t i = colon + 1; i < value.size(); ++i) {
      const wchar_t c = value[i];
      if (c == L'/' || c == L'?' || c == L'#') break;
      if (c < L'0' || c > L'9') {
        port_only = false;
        break;
      }
    }
    if (port_only) return false;
  }
  if (!((value[0] >= L'A' && value[0] <= L'Z') ||
        (value[0] >= L'a' && value[0] <= L'z'))) return false;
  for (size_t i = 1; i < colon; ++i) {
    const wchar_t c = value[i];
    if (!((c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z') ||
          (c >= L'0' && c <= L'9') || c == L'+' || c == L'-' || c == L'.')) {
      return false;
    }
  }
  return true;
}

bool ShouldSearch(const std::wstring& address) {
  if (HasUriScheme(address)) return false;
  if (address.find_first_of(L" \t\r\n") != std::wstring::npos) return true;
  if (address.rfind(L"localhost", 0) == 0) return false;
  if (address.find_first_of(L".:/?#[]") == std::wstring::npos) return true;
  return false;
}

std::string ToUtf8(const std::wstring& value) {
  return CefString(value).ToString();
}

}  // namespace BrowserCtrl::GUI
