#include "client_handler.h"

CefRefPtr<CefLifeSpanHandler> BrowserCtrlHandler::GetLifeSpanHandler() {
  return this;
}

void BrowserCtrlHandler::OnAfterCreated(CefRefPtr<CefBrowser> browser) {
  browser_ = browser;
}

bool BrowserCtrlHandler::DoClose(CefRefPtr<CefBrowser> browser) {
  return false;
}

void BrowserCtrlHandler::OnBeforeClose(CefRefPtr<CefBrowser> browser) {
  if (browser_ && browser_->IsSame(browser)) {
    browser_ = nullptr;
  }
}

CefRefPtr<CefBrowser> BrowserCtrlHandler::GetBrowser() const {
  return browser_;
}
