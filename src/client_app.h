#pragma once

#include "include/cef_app.h"

class BrowserCtrlApp final : public CefApp,
                             public CefBrowserProcessHandler {
 public:
  BrowserCtrlApp() = default;

  CefRefPtr<CefBrowserProcessHandler> GetBrowserProcessHandler() override;

 private:
  IMPLEMENT_REFCOUNTING(BrowserCtrlApp);
};
