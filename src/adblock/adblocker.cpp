#include "adblocker.h"

#include <algorithm>
#include <utility>

#include "adblock_rules.h"

namespace BrowserCtrl::AdBlock {
namespace {

bool ContainsDomain(const std::vector<std::wstring>& domains,
                    const std::wstring& domain) {
  return std::find(domains.begin(), domains.end(), domain) != domains.end();
}

}  // namespace

bool AdBlocker::IsEnabled() const {
  return enabled_.load(std::memory_order_relaxed);
}

void AdBlocker::SetEnabled(bool enabled) {
  enabled_.store(enabled, std::memory_order_relaxed);
  SaveRules();
}

bool AdBlocker::ConfigureRulesFile(const std::wstring& path) {
  std::vector<std::wstring> blocked;
  std::vector<std::wstring> allowed;
  bool enabled = true;
  if (!rule_store_.Load(path, blocked, allowed, enabled)) return false;
  {
    std::lock_guard<std::mutex> lock(rules_mutex_);
    rules_file_path_ = path;
    custom_blocked_domains_ = std::move(blocked);
    allowed_domains_ = std::move(allowed);
  }
  enabled_.store(enabled, std::memory_order_relaxed);
  return true;
}

void AdBlocker::SaveRules() const {
  std::wstring path;
  std::vector<std::wstring> blocked;
  std::vector<std::wstring> allowed;
  {
    std::lock_guard<std::mutex> lock(rules_mutex_);
    path = rules_file_path_;
    blocked = custom_blocked_domains_;
    allowed = allowed_domains_;
  }
  if (!path.empty()) {
    rule_store_.Save(path, blocked, allowed,
                     enabled_.load(std::memory_order_relaxed));
  }
}

bool AdBlocker::AddBlockedDomain(const std::wstring& domain) {
  const std::wstring normalized = Rules::NormalizeDomain(domain);
  if (normalized.empty()) return false;
  {
    std::lock_guard<std::mutex> lock(rules_mutex_);
    if (!ContainsDomain(custom_blocked_domains_, normalized)) {
      if (custom_blocked_domains_.size() >= 2048) return false;
      custom_blocked_domains_.push_back(normalized);
    }
  }
  SaveRules();
  return true;
}

bool AdBlocker::RemoveBlockedDomain(const std::wstring& domain) {
  const std::wstring normalized = Rules::NormalizeDomain(domain);
  if (normalized.empty()) return false;
  bool removed = false;
  {
    std::lock_guard<std::mutex> lock(rules_mutex_);
    const auto old_size = custom_blocked_domains_.size();
    custom_blocked_domains_.erase(
        std::remove(custom_blocked_domains_.begin(),
                    custom_blocked_domains_.end(), normalized),
        custom_blocked_domains_.end());
    removed = custom_blocked_domains_.size() != old_size;
  }
  if (removed) SaveRules();
  return removed;
}

bool AdBlocker::AddAllowedDomain(const std::wstring& domain) {
  const std::wstring normalized = Rules::NormalizeDomain(domain);
  if (normalized.empty()) return false;
  {
    std::lock_guard<std::mutex> lock(rules_mutex_);
    if (!ContainsDomain(allowed_domains_, normalized)) {
      if (allowed_domains_.size() >= 2048) return false;
      allowed_domains_.push_back(normalized);
    }
  }
  SaveRules();
  return true;
}

bool AdBlocker::RemoveAllowedDomain(const std::wstring& domain) {
  const std::wstring normalized = Rules::NormalizeDomain(domain);
  if (normalized.empty()) return false;
  bool removed = false;
  {
    std::lock_guard<std::mutex> lock(rules_mutex_);
    const auto old_size = allowed_domains_.size();
    allowed_domains_.erase(
        std::remove(allowed_domains_.begin(), allowed_domains_.end(), normalized),
        allowed_domains_.end());
    removed = allowed_domains_.size() != old_size;
  }
  if (removed) SaveRules();
  return removed;
}

std::vector<std::wstring> AdBlocker::GetCustomBlockedDomains() const {
  std::lock_guard<std::mutex> lock(rules_mutex_);
  return custom_blocked_domains_;
}

std::vector<std::wstring> AdBlocker::GetAllowedDomains() const {
  std::lock_guard<std::mutex> lock(rules_mutex_);
  return allowed_domains_;
}

bool AdBlocker::ShouldBlockUrl(const std::wstring& url,
                               bool is_navigation,
                               bool is_download) const {
  if (!IsEnabled() || is_navigation || is_download) return false;

  const std::wstring host = Rules::ExtractHost(url);
  if (host.empty()) return false;

  bool blocked = Rules::IsBlockedHost(host);
  {
    std::lock_guard<std::mutex> lock(rules_mutex_);
    for (const auto& domain : allowed_domains_) {
      if (Rules::HostMatchesDomain(host, domain)) return false;
    }
    if (!blocked) {
      for (const auto& domain : custom_blocked_domains_) {
        if (Rules::HostMatchesDomain(host, domain)) {
          blocked = true;
          break;
        }
      }
    }
  }

  if (!blocked) return false;
  blocked_request_count_.fetch_add(1, std::memory_order_relaxed);
  return true;
}

std::uint64_t AdBlocker::GetBlockedRequestCount() const {
  return blocked_request_count_.load(std::memory_order_relaxed);
}

}  // namespace BrowserCtrl::AdBlock
