#pragma once

#include <windows.h>

namespace BrowserCtrl::Settings {
class BrowserSettingsStore;
}

namespace BrowserCtrl::GUI {

void ShowSettingsWindow(HWND owner,
                        BrowserCtrl::Settings::BrowserSettingsStore* store);

}  // namespace BrowserCtrl::GUI
