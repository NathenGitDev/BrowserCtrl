#pragma once

#include "include/cef_request_context.h"

namespace BrowserCtrl::Privacy {

// Identifies the in-memory, non-global request context used by private tabs.
bool IsPrivateRequestContext(
    CefRefPtr<CefRequestContext> request_context);

}  // namespace BrowserCtrl::Privacy
