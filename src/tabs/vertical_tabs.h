#pragma once

#include <string>

namespace BrowserCtrl::Tabs {

inline constexpr int kDefaultVerticalTabsWidth = 240;
inline constexpr int kMinimumVerticalTabsWidth = 180;
inline constexpr int kMaximumVerticalTabsWidth = 320;

// Returns a sidebar width that leaves a usable browser viewport.
int GetVerticalTabsSidebarWidth(int client_width, int preferred_width);

// Builds a readable, bounded label for the native vertical tab list.
std::wstring BuildVerticalTabLabel(const std::wstring& title,
                                   bool is_loading,
                                   bool is_private);

}  // namespace BrowserCtrl::Tabs
