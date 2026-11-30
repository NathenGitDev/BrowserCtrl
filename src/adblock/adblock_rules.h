#pragma once

#include <string>
#include <vector>

namespace BrowserCtrl::AdBlock::Rules {

// Extracts the DNS host from an HTTP(S) URL. Returns an empty string for
// unsupported or malformed URLs.
std::wstring ExtractHost(const std::wstring& url);

// Converts a domain to lowercase ASCII form. Invalid domains return empty.
std::wstring NormalizeDomain(const std::wstring& domain);

// Matches a host exactly or as a subdomain of a domain.
bool HostMatchesDomain(const std::wstring& host, const std::wstring& domain);

// Matches a host exactly or as a subdomain of a built-in blocked domain.
bool IsBlockedHost(const std::wstring& host);

// Conservative built-in advertising and tracking host list.
const std::vector<std::wstring>& DefaultBlockedDomains();

}  // namespace BrowserCtrl::AdBlock::Rules
