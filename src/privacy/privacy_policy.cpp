#include "privacy_policy.h"

namespace BrowserCtrl::Privacy {

bool IsPrivateRequestContext(
    CefRefPtr<CefRequestContext> request_context) {
  return request_context && !request_context->IsGlobal() &&
         request_context->GetCachePath().empty();
}

}  // namespace BrowserCtrl::Privacy
