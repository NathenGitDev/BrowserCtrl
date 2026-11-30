#pragma once

#include <atomic>
#include <cstdint>
#include <string>

namespace BrowserCtrl::AdBlock {

class AdBlocker final {
 public:
  AdBlocker() = default;

  bool IsEnabled() const;
  void SetEnabled(bool enabled);
  bool ShouldBlockUrl(const std::wstring& url,
                      bool is_main_frame_navigation,
                      bool is_download) const;
  std::uint64_t GetBlockedRequestCount() const;

 private:
  std::atomic<bool> enabled_{true};
  mutable std::atomic<std::uint64_t> blocked_request_count_{0};
};

}  // namespace BrowserCtrl::AdBlock
