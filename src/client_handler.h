#pragma once

#include "include/cef_client.h"
#include "include/cef_life_span_handler.h"

class BrowserCtrlHandler final : public CefClient,
                                 public CefLifeSpanHandler {
 public:
  BrowserCtrlHandler() = default;

  CefRefPtr<CefLifeSpanHandler> GetLifeSpanHandler() override;
  void OnAfterCreated(CefRefPtr<CefBrowser> browser) override;
  bool DoClose(CefRefPtr<CefBrowser> browser) override;
  void OnBeforeClose(CefRefPtr<CefBrowser> browser) override;

  CefRefPtr<CefBrowser> GetBrowser() const;

 private:
  CefRefPtr<CefBrowser> browser_;

  IMPLEMENT_REFCOUNTING(BrowserCtrlHandler);
};
