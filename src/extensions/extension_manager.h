#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace BrowserCtrl::Extensions {

class ExtensionManager {
 public:
  // Discovers unpacked extensions under %LOCALAPPDATA%/BrowserCtrl/Extensions.
  // The returned paths are passed to CEF's Chrome runtime at process startup.
  bool DiscoverInstalled();
  const std::wstring& GetExtensionDirectory() const;
  const std::wstring& GetLoadExtensionArgument() const;
  std::size_t GetDiscoveredCount() const;

 private:
  std::wstring extension_directory_;
  std::wstring load_extension_argument_;
  std::vector<std::wstring> discovered_extensions_;
};

}  // namespace BrowserCtrl::Extensions
