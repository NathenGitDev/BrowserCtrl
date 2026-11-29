#include <windows.h>

#include "include/cef_app.h"
#include "include/cef_browser.h"

#include "client_app.h"
#include "client_handler.h"
#include "gui/browser_window.h"

namespace {
constexpr int kToolbarHeight = 42;
}

int APIENTRY wWinMain(HINSTANCE instance, HINSTANCE, wchar_t*, int show_command) {
  CefMainArgs main_args(instance);
  CefRefPtr<BrowserCtrlApp> app(new BrowserCtrlApp);

  const int exit_code = CefExecuteProcess(main_args, app, nullptr);
  if (exit_code >= 0) {
    return exit_code;
  }

  CefSettings settings;
  // Development scaffold only: enable the Chromium sandbox before release.
  settings.no_sandbox = true;
  settings.multi_threaded_message_loop = false;
  CefString(&settings.browser_subprocess_path).FromWString(L"");

  if (!CefInitialize(main_args, settings, app, nullptr)) {
    return 1;
  }

  HWND main_window = BrowserCtrl::GUI::CreateMainWindow(instance);
  if (!main_window) {
    CefShutdown();
    return 1;
  }

  CefRefPtr<BrowserCtrlHandler> handler(new BrowserCtrlHandler());
  handler->SetMainWindow(main_window);
  BrowserCtrl::GUI::SetBrowserHandler(handler.get());

  ShowWindow(main_window, show_command);
  UpdateWindow(main_window);

  RECT client{};
  GetClientRect(main_window, &client);

  CefWindowInfo window_info;
  window_info.SetAsChild(
      main_window,
      CefRect(0, kToolbarHeight, client.right,
              client.bottom > kToolbarHeight
                  ? client.bottom - kToolbarHeight
                  : 0));

  CefBrowserSettings browser_settings;
  if (!CefBrowserHost::CreateBrowser(
          window_info, handler, "https://example.com",
          browser_settings, nullptr, nullptr)) {
    DestroyWindow(main_window);
    BrowserCtrl::GUI::SetBrowserHandler(nullptr);
    handler = nullptr;
    CefShutdown();
    return 1;
  }

  CefRunMessageLoop();
  BrowserCtrl::GUI::SetBrowserHandler(nullptr);
  handler = nullptr;
  CefShutdown();
  return 0;
}
