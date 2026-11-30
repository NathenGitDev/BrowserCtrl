#pragma once

#include <string>

namespace BrowserCtrl::GUI {

// Returns true when the input begins with a syntactically valid URI scheme.
bool HasUriScheme(const std::wstring& value);

// Determines whether an address-bar value should be treated as a search query.
bool ShouldSearch(const std::wstring& address);

// Converts a Windows wide string to UTF-8 for CEF APIs.
std::string ToUtf8(const std::wstring& value);

}  // namespace BrowserCtrl::GUI
