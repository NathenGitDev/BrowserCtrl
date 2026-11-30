#pragma once

#include <filesystem>

namespace BrowserCtrl::Extensions {

// Validates extension manifests and rejects unsafe filesystem layouts.
bool HasManifest(const std::filesystem::path& directory);
bool ContainsReparsePoint(const std::filesystem::path& root);
bool IsSafeExtensionName(const std::filesystem::path& name);
bool IsWithinDirectory(const std::filesystem::path& candidate,
                       const std::filesystem::path& parent);

}  // namespace BrowserCtrl::Extensions
