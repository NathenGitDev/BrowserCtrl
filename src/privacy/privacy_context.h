#pragma once

#include "include/cef_request_context.h"

namespace BrowserCtrl::Privacy {

// Creates an isolated, in-memory request context. An empty cache path keeps
// cookies, local storage, and cache data out of the persistent browser profile.
CefRefPtr<CefRequestContext> CreatePrivateRequestContext();

}  // namespace BrowserCtrl::Privacy
