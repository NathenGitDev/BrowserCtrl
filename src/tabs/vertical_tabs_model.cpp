#include "vertical_tabs_model.h"

#include <algorithm>

namespace BrowserCtrl::Tabs {

bool VerticalTabsState::IsEnabled() const noexcept {
  return enabled_;
}

bool VerticalTabsState::Toggle() noexcept {
  enabled_ = !enabled_;
  return enabled_;
}

int VerticalTabsState::PreferredWidth() const noexcept {
  return preferred_width_;
}

void VerticalTabsState::SetPreferredWidth(int width) noexcept {
  preferred_width_ = std::clamp(width, kMinimumVerticalTabsWidth,
                                kMaximumVerticalTabsWidth);
}

int VerticalTabsState::SidebarWidth(int client_width) const noexcept {
  return GetVerticalTabsSidebarWidth(client_width, preferred_width_);
}

}  // namespace BrowserCtrl::Tabs
