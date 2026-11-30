#include "adblock_rules.h"

#include <algorithm>
#include <cwctype>

namespace BrowserCtrl::AdBlock::Rules {
namespace {

std::wstring Lowercase(std::wstring value) {
  std::transform(value.begin(), value.end(), value.begin(),
                 [](wchar_t ch) { return static_cast<wchar_t>(std::towlower(ch)); });
  return value;
}

}  // namespace

std::wstring ExtractHost(const std::wstring& url) {
  const size_t scheme_end = url.find(L"://");
  if (scheme_end == std::wstring::npos) return {};

  const std::wstring scheme = Lowercase(url.substr(0, scheme_end));
  if (scheme != L"http" && scheme != L"https") return {};

  const size_t host_start = scheme_end + 3;
  const size_t host_end = url.find_first_of(L"/?#", host_start);
  std::wstring authority = url.substr(
      host_start, host_end == std::wstring::npos
                      ? std::wstring::npos
                      : host_end - host_start);

  const size_t at = authority.rfind(L'@');
  if (at != std::wstring::npos) authority.erase(0, at + 1);
  if (authority.empty() || authority.front() == L'[') return {};

  const size_t port = authority.find(L':');
  if (port != std::wstring::npos) authority.resize(port);

  while (!authority.empty() && authority.back() == L'.')
    authority.pop_back();
  return Lowercase(authority);
}

const std::vector<std::wstring>& DefaultBlockedDomains() {
  static const std::vector<std::wstring> domains = {
      L"doubleclick.net",
      L"googlesyndication.com",
      L"googleadservices.com",
      L"googletagservices.com",
      L"adservice.google.com",
      L"amazon-adsystem.com",
      L"adnxs.com",
      L"taboola.com",
      L"outbrain.com",
      L"criteo.com",
      L"adsrvr.org",
      L"scorecardresearch.com",
      L"pubmatic.com",
      L"rubiconproject.com",
  };
  return domains;
}

bool IsBlockedHost(const std::wstring& host) {
  if (host.empty()) return false;
  const std::wstring normalized = Lowercase(host);
  for (const auto& domain : DefaultBlockedDomains()) {
    if (normalized == domain) return true;
    if (normalized.size() > domain.size() &&
        normalized.compare(normalized.size() - domain.size(),
                           domain.size(), domain) == 0 &&
        normalized[normalized.size() - domain.size() - 1] == L'.') {
      return true;
    }
  }
  return false;
}

}  // namespace BrowserCtrl::AdBlock::Rules
