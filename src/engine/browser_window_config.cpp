#include "browser_window_config.h"

#include "browser_layout.h"

namespace BrowserCtrl::Engine {

void ConfigureBrowserWindow(CefWindowInfo& window_info, HWND parent,
                            const RECT& client_bounds) {
  const RECT bounds = GetBrowserContentBounds(client_bounds);
  window_info.SetAsChild(
      parent,
      CefRect(bounds.left, bounds.top, bounds.right - bounds.left,
              bounds.bottom - bounds.top));
  // Chrome runtime style is required for Chromium extension support.
  window_info.runtime_style = CEF_RUNTIME_STYLE_CHROME;
}

}  // namespace BrowserCtrl::Engine
