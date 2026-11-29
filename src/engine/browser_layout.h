#pragma once

#include <windows.h>

namespace BrowserCtrl::Engine {

// Shared client-area geometry used by both browser creation and resizing.
RECT GetBrowserContentBounds(const RECT& client_bounds);

}  // namespace BrowserCtrl::Engine
