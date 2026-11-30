#pragma once

#include <windows.h>

#include "include/cef_browser.h"

namespace BrowserCtrl::Engine {

// Applies the shared child-window bounds and Chrome runtime style to a CEF window.
void ConfigureBrowserWindow(CefWindowInfo& window_info, HWND parent,
                            const RECT& client_bounds);

}  // namespace BrowserCtrl::Engine
