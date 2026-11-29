#include "browser_layout.h"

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

RECT GetBrowserContentBounds(const RECT& client_bounds) {
  RECT bounds{};
  bounds.left = client_bounds.left;
  bounds.top = kBrowserTop;
  bounds.right = std::max(client_bounds.left, client_bounds.right);
  bounds.bottom = std::max(bounds.top, client_bounds.bottom - kStatusBarHeight);
  return bounds;
}

}  // namespace BrowserCtrl::Engine
