#include "vertical_tabs.h"

#include <algorithm>

namespace BrowserCtrl::Tabs {

int GetVerticalTabsSidebarWidth(int client_width, int preferred_width) {
  const int minimum_for_viewport =
      std::min(kMinimumVerticalTabsWidth, std::max(120, client_width / 3));
  const int maximum_for_viewport =
      std::max(minimum_for_viewport,
               std::min(kMaximumVerticalTabsWidth, client_width / 2));
  return std::clamp(preferred_width, minimum_for_viewport,
                    maximum_for_viewport);
}

std::wstring BuildVerticalTabLabel(const std::wstring& title,
                                   bool is_loading,
                                   bool is_private) {
  std::wstring label;
  if (is_private) label += L"Private · ";
  if (is_loading) label += L"Loading · ";
  label += title.empty() ? L"New tab" : title;
  if (label.size() > 72) label = label.substr(0, 69) + L"...";
  return label;
}

}  // namespace BrowserCtrl::Tabs
