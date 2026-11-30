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

bool IsAsciiAlphaNumeric(wchar_t ch) {
  return (ch >= L'a' && ch <= L'z') || (ch >= L'0' && ch <= L'9');
}

}  // namespace

std::wstring NormalizeDomain(const std::wstring& domain) {
  std::wstring normalized = Lowercase(domain);
  while (!normalized.empty() && normalized.back() == L'.')
    normalized.pop_back();
  if (normalized.empty() || normalized.size() > 253) return {};

  size_t label_start = 0;
  while (label_start < normalized.size()) {
    const size_t dot = normalized.find(L'.', label_start);
    const size_t label_end =
        dot == std::wstring::npos ? normalized.size() : dot;
    const size_t label_size = label_end - label_start;
    if (label_size == 0 || label_size > 63 ||
        normalized[label_start] == L'-' ||
        normalized[label_end - 1] == L'-') {
      return {};
    }
    for (size_t i = label_start; i < label_end; ++i) {
      if (!IsAsciiAlphaNumeric(normalized[i]) && normalized[i] != L'-')
        return {};
    }
    if (dot == std::wstring::npos) break;
    label_start = dot + 1;
  }
  return normalized;
}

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
  if (port != std::wstring::npos) {
    const std::wstring port_text = authority.substr(port + 1);
    if (port_text.empty() ||
        !std::all_of(port_text.begin(), port_text.end(),
                     [](wchar_t ch) { return ch >= L'0' && ch <= L'9'; })) {
      return {};
    }
    authority.resize(port);
  }

  return NormalizeDomain(authority);
}

bool HostMatchesDomain(const std::wstring& host, const std::wstring& domain) {
  const std::wstring normalized_host = NormalizeDomain(host);
  const std::wstring normalized_domain = NormalizeDomain(domain);
  if (normalized_host.empty() || normalized_domain.empty()) return false;
  if (normalized_host == normalized_domain) return true;
  return normalized_host.size() > normalized_domain.size() &&
         normalized_host.compare(normalized_host.size() - normalized_domain.size(),
                                 normalized_domain.size(),
                                 normalized_domain) == 0 &&
         normalized_host[normalized_host.size() - normalized_domain.size() - 1] == L'.';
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
      L"rubiconproject.com",\n      L"adform.net", L"adroll.com", L"advertising.com", L"adzerk.net",\n      L"bidswitch.net", L"bluekai.com", L"casalemedia.com",\n      L"contextweb.com", L"demdex.net", L"exelator.com",\n      L"eyeota.net", L"flashtalking.com", L"lijit.com",\n      L"mathtag.com", L"media.net", L"moatads.com", L"openx.net",\n      L"quantserve.com", L"quantcount.com", L"sharethrough.com",\n      L"smartadserver.com", L"spotxchange.com", L"teads.tv",\n      L"turn.com", L"yieldmo.com", L"zemanta.com", L"zedo.com",
  };
  return domains;
}

bool IsBlockedHost(const std::wstring& host) {
  for (const auto& domain : DefaultBlockedDomains()) {
    if (HostMatchesDomain(host, domain)) return true;
  }
  return false;
}

}  // namespace BrowserCtrl::AdBlock::Rules
