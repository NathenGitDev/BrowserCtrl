#pragma once

#include <windows.h>

namespace BrowserCtrl::Engine {

// Shared client-area geometry used by both browser creation and resizing.
RECT GetBrowserContentBounds(const RECT& client_bounds,
                            bool vertical_tabs_enabled = false,
                            int vertical_tabs_width = 240);

}  // namespace BrowserCtrl::Engine
