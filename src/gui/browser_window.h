#pragma once

#include <windows.h>

class BrowserCtrlHandler;

namespace BrowserCtrl::GUI {

HWND CreateMainWindow(HINSTANCE instance);
void SetBrowserHandler(BrowserCtrlHandler* handler);

}  // namespace BrowserCtrl::GUI
