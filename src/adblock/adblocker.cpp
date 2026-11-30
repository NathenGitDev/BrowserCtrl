#include "adblocker.h"

#include "adblock_rules.h"

namespace BrowserCtrl::AdBlock {

bool AdBlocker::IsEnabled() const {
  return enabled_.load(std::memory_order_relaxed);
}

void AdBlocker::SetEnabled(bool enabled) {
  enabled_.store(enabled, std::memory_order_relaxed);
}

bool AdBlocker::ShouldBlockUrl(const std::wstring& url,
                               bool is_main_frame_navigation,
                               bool is_download) const {
  if (!IsEnabled() || is_main_frame_navigation || is_download) return false;

  const std::wstring host = Rules::ExtractHost(url);
  if (!Rules::IsBlockedHost(host)) return false;

  blocked_request_count_.fetch_add(1, std::memory_order_relaxed);
  return true;
}

std::uint64_t AdBlocker::GetBlockedRequestCount() const {
  return blocked_request_count_.load(std::memory_order_relaxed);
}

}  // namespace BrowserCtrl::AdBlock
