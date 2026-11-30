#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

#include "adblock_store.h"

namespace BrowserCtrl::AdBlock {

class AdBlocker final {
 public:
  AdBlocker() = default;

  bool IsEnabled() const;
  void SetEnabled(bool enabled);
  bool ConfigureRulesFile(const std::wstring& path);
  bool AddBlockedDomain(const std::wstring& domain);
  bool RemoveBlockedDomain(const std::wstring& domain);
  bool AddAllowedDomain(const std::wstring& domain);
  bool RemoveAllowedDomain(const std::wstring& domain);
  std::vector<std::wstring> GetCustomBlockedDomains() const;
  std::vector<std::wstring> GetAllowedDomains() const;
  bool ShouldBlockUrl(const std::wstring& url,
                      bool is_navigation,
                      bool is_download) const;
  std::uint64_t GetBlockedRequestCount() const;

 private:
  std::atomic<bool> enabled_{true};
  mutable std::atomic<std::uint64_t> blocked_request_count_{0};
  mutable std::mutex rules_mutex_;
  std::vector<std::wstring> custom_blocked_domains_;
  std::vector<std::wstring> allowed_domains_;
  std::wstring rules_file_path_;
  RuleStore rule_store_;
  void SaveRules() const;
};

}  // namespace BrowserCtrl::AdBlock
