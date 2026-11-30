#include "browser_layout.h"

#include "tabs/vertical_tabs.h"

#include <algorithm>

namespace BrowserCtrl::Engine {
namespace {
constexpr int kTabBarHeight = 34;
constexpr int kToolbarHeight = 42;
constexpr int kFindBarHeight = 32;
constexpr int kStatusBarHeight = 24;
constexpr int kBrowserTop =
    kTabBarHeight + kToolbarHeight + kFindBarHeight;
}

RECT GetBrowserContentBounds(const RECT& client_bounds,
                            bool vertical_tabs_enabled,
                            int vertical_tabs_width) {
  RECT bounds{};
  bounds.left = client_bounds.left;
  if (vertical_tabs_enabled) {
    bounds.left += BrowserCtrl::Tabs::GetVerticalTabsSidebarWidth(
        client_bounds.right - client_bounds.left, vertical_tabs_width);
  }
  bounds.top = kBrowserTop;
  bounds.right = std::max(bounds.left, client_bounds.right);
  bounds.bottom = std::max(bounds.top, client_bounds.bottom - kStatusBarHeight);
  return bounds;
}

}  // namespace BrowserCtrl::Engine
