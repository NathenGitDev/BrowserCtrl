#include "client_app.h"

CefRefPtr<CefBrowserProcessHandler>
BrowserCtrlApp::GetBrowserProcessHandler() {
  return this;
}
