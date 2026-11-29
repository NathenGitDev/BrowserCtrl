#pragma once

#include <windows.h>

class BrowserCtrlHandler;
class BrowserStore;
namespace BrowserCtrl::Extensions {
class ExtensionManager;
}

namespace BrowserCtrl::GUI {

HWND CreateMainWindow(HINSTANCE instance);
void SetBrowserHandler(BrowserCtrlHandler* handler);
void SetBrowserStore(BrowserStore* store);
void SetExtensionManager(BrowserCtrl::Extensions::ExtensionManager* manager);

}  // namespace BrowserCtrl::GUI
