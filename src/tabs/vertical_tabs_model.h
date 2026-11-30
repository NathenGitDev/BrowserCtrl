#pragma once

#include "vertical_tabs.h"

namespace BrowserCtrl::Tabs {

// Session-scoped state for the optional vertical tab rail.
class VerticalTabsState {
 public:
  bool IsEnabled() const noexcept;
  bool Toggle() noexcept;
  int PreferredWidth() const noexcept;
  void SetPreferredWidth(int width) noexcept;
  int SidebarWidth(int client_width) const noexcept;

 private:
  bool enabled_ = false;
  int preferred_width_ = kDefaultVerticalTabsWidth;
};

}  // namespace BrowserCtrl::Tabs
