#pragma once

#include <string>
#include <vector>

namespace BrowserCtrl::AdBlock::Rules {

// Extracts the DNS host from an HTTP(S) URL. Returns an empty string for
// unsupported or malformed URLs.
std::wstring ExtractHost(const std::wstring& url);

// Matches a host exactly or as a subdomain of a blocked domain.
bool IsBlockedHost(const std::wstring& host);

// Conservative built-in advertising and tracking host list.
const std::vector<std::wstring>& DefaultBlockedDomains();

}  // namespace BrowserCtrl::AdBlock::Rules
