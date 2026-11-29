#include <windows.h>

#include "include/cef_app.h"

#include "client_app.h"
#include "client_handler.h"
#include "gui/browser_window.h"
#include "profile/browser_store.h"

int APIENTRY wWinMain(HINSTANCE instance, HINSTANCE, wchar_t*, int show_command) {
  CefMainArgs main_args(instance);
  CefRefPtr<BrowserCtrlApp> app(new BrowserCtrlApp);

  const int exit_code = CefExecuteProcess(main_args, app, nullptr);
  if (exit_code >= 0) return exit_code;

  CefSettings settings;
  // Development scaffold only: enable the Chromium sandbox before release.
  settings.no_sandbox = true;
  settings.multi_threaded_message_loop = false;
  CefString(&settings.browser_subprocess_path).FromWString(L"");

  if (!CefInitialize(main_args, settings, app, nullptr)) return 1;

  HWND main_window = BrowserCtrl::GUI::CreateMainWindow(instance);
  if (!main_window) {
    CefShutdown();
    return 1;
  }

  BrowserStore store;
  BrowserCtrl::GUI::SetBrowserStore(&store);

  CefRefPtr<BrowserCtrlHandler> handler(new BrowserCtrlHandler());
  handler->SetMainWindow(main_window);
  BrowserCtrl::GUI::SetBrowserHandler(handler.get());

  ShowWindow(main_window, show_command);
  UpdateWindow(main_window);

  if (!handler->CreateTab(L"https://example.com")) {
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
