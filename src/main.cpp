#include <windows.h>

#include "include/cef_app.h"

#include "client_app.h"
#include "client_handler.h"
#include "gui/browser_window.h"
#include "profile/browser_store.h"
#include "extensions/extension_manager.h"

int APIENTRY wWinMain(HINSTANCE instance, HINSTANCE, wchar_t*, int show_command) {
  BrowserCtrl::Extensions::ExtensionManager extension_manager;
  extension_manager.DiscoverInstalled();

  CefMainArgs main_args(instance);
  CefRefPtr<BrowserCtrlApp> app(
      new BrowserCtrlApp(extension_manager.GetLoadExtensionArgument()));

  const int exit_code = CefExecuteProcess(main_args, app, nullptr);
  if (exit_code >= 0) return exit_code;

  BrowserStore store;

  CefSettings settings;
  // Development scaffold only: enable the Chromium sandbox before release.
  settings.no_sandbox = true;
  settings.multi_threaded_message_loop = false;
  settings.persist_session_cookies = true;
  CefString(&settings.cache_path).FromWString(store.GetCachePath());
  CefString(&settings.browser_subprocess_path).FromWString(L"");

  if (!CefInitialize(main_args, settings, app, nullptr)) return 1;

  HWND main_window = BrowserCtrl::GUI::CreateMainWindow(instance);
  if (!main_window) {
    CefShutdown();
    return 1;
  }

  BrowserCtrl::GUI::SetBrowserStore(&store);
  BrowserCtrl::GUI::SetExtensionManager(&extension_manager);

  CefRefPtr<BrowserCtrlHandler> handler(new BrowserCtrlHandler());
  handler->ConfigureAdBlockRules(store.GetAdBlockRulesPath());
  handler->SetMainWindow(main_window);
  BrowserCtrl::GUI::SetBrowserHandler(handler.get());

  ShowWindow(main_window, show_command);
  UpdateWindow(main_window);

  const auto saved_tabs = store.GetSession();
  bool created_any_tab = false;
  if (saved_tabs.empty()) {
    created_any_tab = handler->CreateTab(L"https://example.com");
  } else {
    for (const auto& tab : saved_tabs) {
      if (tab.url.empty()) continue;
      if (handler->CreateTab(tab.url)) created_any_tab = true;
    }
  }

  if (!created_any_tab) {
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
