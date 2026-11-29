#pragma once

#include <string>

#include "include/cef_app.h"

class BrowserCtrlApp final : public CefApp,
                             public CefBrowserProcessHandler {
 public:
  explicit BrowserCtrlApp(std::wstring extension_paths = {});

  CefRefPtr<CefBrowserProcessHandler> GetBrowserProcessHandler() override;
  void OnBeforeCommandLineProcessing(
      const CefString& process_type,
      CefRefPtr<CefCommandLine> command_line) override;

 private:
  std::wstring extension_paths_;

  IMPLEMENT_REFCOUNTING(BrowserCtrlApp);
};
