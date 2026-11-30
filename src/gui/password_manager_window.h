#pragma once

#include <windows.h>

namespace BrowserCtrl::Passwords {
class PasswordVault;
}

namespace BrowserCtrl::GUI {

void ShowPasswordManagerWindow(HWND owner,
                               BrowserCtrl::Passwords::PasswordVault* vault);

}  // namespace BrowserCtrl::GUI
