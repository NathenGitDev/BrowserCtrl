#pragma once

#include <string>
#include <vector>

namespace BrowserCtrl::Extensions {

struct ExtensionInfo {
  std::wstring name;
  std::wstring directory;
  std::wstring version;
  int manifest_version = 0;
  bool has_service_worker = false;
  bool enabled = false;
};

class ExtensionManager {
 public:
  // Discovers unpacked extensions under %LOCALAPPDATA%/BrowserCtrl/Extensions.
  // Enabled extension paths are passed to CEF before process startup.
  bool DiscoverInstalled();
  bool InstallFromDirectory(const std::wstring& source_directory);
  bool SetEnabled(const std::wstring& extension_directory, bool enabled);
  bool Remove(const std::wstring& extension_directory);

  const std::wstring& GetExtensionDirectory() const;
  const std::wstring& GetLoadExtensionArgument() const;
  const std::vector<ExtensionInfo>& GetExtensions() const;

 private:
  bool IsManagedExtension(const std::wstring& extension_directory) const;

  std::wstring extension_directory_;
  std::wstring load_extension_argument_;
  std::vector<ExtensionInfo> discovered_extensions_;
};

}  // namespace BrowserCtrl::Extensions
