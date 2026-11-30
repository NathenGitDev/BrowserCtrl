#pragma once

#include <windows.h>

namespace BrowserCtrl::GUI {

// Applies the Northstar dark, Fluent-inspired visual system to a native window
// and all controls that already exist beneath it.
void ApplyTheme(HWND window);

}  // namespace BrowserCtrl::GUI
