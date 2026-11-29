#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "include/cef_request_context.h"

namespace BrowserCtrl::Extensions {

class ExtensionManager {
 public:
  // Looks for unpacked extensions under %LOCALAPPDATA%/BrowserCtrl/Extensions
  // and asks CEF to load each directory containing a manifest.json.
  bool LoadInstalled(CefRefPtr<CefRequestContext> context);
  const std::wstring& GetExtensionDirectory() const;
  std::size_t GetDiscoveredCount() const;

 private:
  std::wstring extension_directory_;
  std::vector<std::wstring> discovered_extensions_;
};

}  // namespace BrowserCtrl::Extensions
