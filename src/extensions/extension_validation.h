#pragma once

#include <filesystem>
#include <string>

namespace BrowserCtrl::Extensions {

// Parsed manifest metadata used for compatibility diagnostics.
struct ExtensionManifestInfo {
  std::wstring name;
  std::wstring version;
  int manifest_version = 0;
  bool has_service_worker = false;
};

// Parses bounded JSON and validates the required manifest identity fields.
bool ReadManifestInfo(const std::filesystem::path& directory,
                      ExtensionManifestInfo& info);
// Validates extension manifests and rejects unsafe filesystem layouts.
bool HasManifest(const std::filesystem::path& directory);
bool ContainsReparsePoint(const std::filesystem::path& root);
bool IsSafeExtensionName(const std::filesystem::path& name);
bool IsWithinDirectory(const std::filesystem::path& candidate,
                       const std::filesystem::path& parent);

}  // namespace BrowserCtrl::Extensions
