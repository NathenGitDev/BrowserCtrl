#pragma once

#include <windows.h>

#include "include/cef_client.h"
#include "include/cef_display_handler.h"
#include "include/cef_life_span_handler.h"
#include "include/cef_load_handler.h"

class BrowserCtrlHandler final : public CefClient,
                                 public CefLifeSpanHandler,
                                 public CefDisplayHandler,
                                 public CefLoadHandler {
 public:
  BrowserCtrlHandler() = default;

  void SetMainWindow(HWND window);
  CefRefPtr<CefLifeSpanHandler> GetLifeSpanHandler() override;
  CefRefPtr<CefDisplayHandler> GetDisplayHandler() override;
  CefRefPtr<CefLoadHandler> GetLoadHandler() override;

  void OnAfterCreated(CefRefPtr<CefBrowser> browser) override;
  bool DoClose(CefRefPtr<CefBrowser> browser) override;
  void OnBeforeClose(CefRefPtr<CefBrowser> browser) override;

  void OnAddressChange(CefRefPtr<CefBrowser> browser,
                       CefRefPtr<CefFrame> frame,
                       const CefString& url) override;
  void OnTitleChange(CefRefPtr<CefBrowser> browser,
                     const CefString& title) override;
  void OnLoadingStateChange(CefRefPtr<CefBrowser> browser,
                            bool is_loading,
                            bool can_go_back,
                            bool can_go_forward) override;

  CefRefPtr<CefBrowser> GetBrowser() const;
  bool IsClosing() const;

 private:
  HWND main_window_ = nullptr;
  CefRefPtr<CefBrowser> browser_;
  bool is_closing_ = false;

  IMPLEMENT_REFCOUNTING(BrowserCtrlHandler);
};
