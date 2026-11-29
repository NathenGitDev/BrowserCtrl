#include "privacy_context.h"

namespace BrowserCtrl::Privacy {

CefRefPtr<CefRequestContext> CreatePrivateRequestContext() {
  CefRequestContextSettings settings;
  // An empty cache_path is CEF's incognito-mode storage configuration.
  CefString(&settings.cache_path).clear();
  settings.persist_session_cookies = false;
  return CefRequestContext::CreateContext(settings, nullptr);
}

}  // namespace BrowserCtrl::Privacy
