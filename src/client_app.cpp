#include "client_app.h"

#include <utility>

BrowserCtrlApp::BrowserCtrlApp(std::wstring extension_paths)
    : extension_paths_(std::move(extension_paths)) {}

CefRefPtr<CefBrowserProcessHandler>
BrowserCtrlApp::GetBrowserProcessHandler() {
  return this;
}

void BrowserCtrlApp::OnBeforeCommandLineProcessing(
    const CefString& process_type,
    CefRefPtr<CefCommandLine> command_line) {
  // The load-extension switch is a browser-process startup option. Do not
  // propagate it to renderer, GPU, or utility subprocesses.
  if (process_type.empty() && command_line && !extension_paths_.empty()) {
    command_line->AppendSwitchWithValue(
        "load-extension", CefString(extension_paths_));
  }
}
