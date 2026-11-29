#pragma once

#include <windows.h>

class BrowserCtrlHandler;
class BrowserStore;

namespace BrowserCtrl::GUI {

HWND CreateMainWindow(HINSTANCE instance);
void SetBrowserHandler(BrowserCtrlHandler* handler);
void SetBrowserStore(BrowserStore* store);

}  // namespace BrowserCtrl::GUI
