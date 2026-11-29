#include "client_handler.h"

namespace {
constexpr UINT kAddressChangedMessage = WM_APP + 1;
constexpr UINT kTitleChangedMessage = WM_APP + 2;
constexpr UINT kBrowserCreatedMessage = WM_APP + 3;
}

void BrowserCtrlHandler::SetMainWindow(HWND window) {
  main_window_ = window;
}

CefRefPtr<CefLifeSpanHandler> BrowserCtrlHandler::GetLifeSpanHandler() {
  return this;
}

CefRefPtr<CefDisplayHandler> BrowserCtrlHandler::GetDisplayHandler() {
  return this;
}

CefRefPtr<CefLoadHandler> BrowserCtrlHandler::GetLoadHandler() {
  return this;
}

void BrowserCtrlHandler::OnAfterCreated(CefRefPtr<CefBrowser> browser) {
  browser_ = browser;
  if (main_window_) {
    PostMessageW(main_window_, kBrowserCreatedMessage, 0, 0);
  }
}

bool BrowserCtrlHandler::DoClose(CefRefPtr<CefBrowser> browser) {
  if (browser_ && browser_->IsSame(browser)) {
    // The next WM_CLOSE is CEF's confirmation that the page allowed closing.
    is_closing_ = true;
  }
  return false;
}

void BrowserCtrlHandler::OnBeforeClose(CefRefPtr<CefBrowser> browser) {
  if (browser_ && browser_->IsSame(browser)) {
    browser_ = nullptr;
  }
}

void BrowserCtrlHandler::OnAddressChange(CefRefPtr<CefBrowser> browser,
                                         CefRefPtr<CefFrame> frame,
                                         const CefString& url) {
  if (!frame->IsMain() || !main_window_) {
    return;
  }

  auto* value = new std::wstring(url.ToWString());
  if (!PostMessageW(main_window_, kAddressChangedMessage, 0,
                    reinterpret_cast<LPARAM>(value))) {
    delete value;
  }
}

void BrowserCtrlHandler::OnTitleChange(CefRefPtr<CefBrowser> browser,
                                       const CefString& title) {
  if (!main_window_) {
    return;
  }

  auto* value = new std::wstring(title.ToWString());
  if (!PostMessageW(main_window_, kTitleChangedMessage, 0,
                    reinterpret_cast<LPARAM>(value))) {
    delete value;
  }
}

void BrowserCtrlHandler::OnLoadingStateChange(CefRefPtr<CefBrowser> browser,
                                               bool is_loading,
                                               bool can_go_back,
                                               bool can_go_forward) {
  // Navigation state is exposed here for toolbar enable/disable handling.
  // The UI can be updated in a later step without touching CEF from another thread.
}

CefRefPtr<CefBrowser> BrowserCtrlHandler::GetBrowser() const {
  return browser_;
}

bool BrowserCtrlHandler::IsClosing() const {
  return is_closing_;
}
