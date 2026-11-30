#pragma once

#include <string>
#include <vector>

namespace BrowserCtrl::AdBlock {

// Bounded, local-only persistence for custom domain rules.
class RuleStore final {
 public:
  bool Load(const std::wstring& path,
            std::vector<std::wstring>& blocked,
            std::vector<std::wstring>& allowed,
            bool& enabled) const;
  bool Save(const std::wstring& path,
            const std::vector<std::wstring>& blocked,
            const std::vector<std::wstring>& allowed,
            bool enabled) const;
};

}  // namespace BrowserCtrl::AdBlock
