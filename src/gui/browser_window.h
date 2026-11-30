#pragma once

#include <windows.h>

class BrowserCtrlHandler;
class BrowserStore;
namespace BrowserCtrl::Passwords { class PasswordVault; }
namespace BrowserCtrl::Settings { class BrowserSettingsStore; }
namespace BrowserCtrl::Extensions {
class ExtensionManager;
}

namespace BrowserCtrl::GUI {

HWND CreateMainWindow(HINSTANCE instance);
void SetBrowserHandler(BrowserCtrlHandler* handler);
void SetBrowserStore(BrowserStore* store);
void SetPasswordVault(BrowserCtrl::Passwords::PasswordVault* vault);
void SetSettingsStore(BrowserCtrl::Settings::BrowserSettingsStore* store);
void SetExtensionManager(BrowserCtrl::Extensions::ExtensionManager* manager);

}  // namespace BrowserCtrl::GUI
