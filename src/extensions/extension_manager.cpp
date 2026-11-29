#include "extension_manager.h"

#include <windows.h>
#include <shlobj.h>

#include <algorithm>
#include <cwchar>
#include <filesystem>
#include <string>
#include <system_error>
#include <utility>

namespace BrowserCtrl::Extensions {
namespace fs = std::filesystem;
namespace {

bool HasManifest(const fs::path& directory) {
  std::error_code error;
  return fs::is_regular_file(directory / L"manifest.json", error) && !error;
}

bool ContainsReparsePoint(const fs::path& root) {
  const DWORD root_attributes = GetFileAttributesW(root.c_str());
  if (root_attributes == INVALID_FILE_ATTRIBUTES ||
      (root_attributes & FILE_ATTRIBUTE_REPARSE_POINT)) return true;
  std::error_code error;
  fs::recursive_directory_iterator it(
      root, fs::directory_options::skip_permission_denied, error);
  const fs::recursive_directory_iterator end;
  for (; !error && it != end; it.increment(error)) {
    const auto status = it->symlink_status(error);
    if (error) return true;
    const DWORD attributes = GetFileAttributesW(it->path().c_str());
    if (fs::is_symlink(status) || attributes == INVALID_FILE_ATTRIBUTES ||
        (attributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
      return true;
    }
  }
  return static_cast<bool>(error);
}

bool IsSafeExtensionName(const fs::path& name) {
  if (name.empty() || name == L"." || name == L"..") return false;
  const std::wstring value = name.native();
  return value.find_first_of(L"\\/:") == std::wstring::npos;
}

bool IsWithinDirectory(const fs::path& candidate, const fs::path& parent) {
  std::error_code error;
  const std::wstring candidate_path = fs::weakly_canonical(candidate, error).wstring();
  if (error) return true;
  const std::wstring parent_path = fs::weakly_canonical(parent, error).wstring();
  if (error || candidate_path.size() < parent_path.size()) return true;
  if (_wcsnicmp(candidate_path.c_str(), parent_path.c_str(),
                parent_path.size()) != 0) return false;
  return candidate_path.size() == parent_path.size() ||
         candidate_path[parent_path.size()] == L'\\' ||
         candidate_path[parent_path.size()] == L'/';
}

}  // namespace

bool ExtensionManager::DiscoverInstalled() {
  discovered_extensions_.clear();
  load_extension_argument_.clear();

  wchar_t local_app_data[MAX_PATH]{};
  if (FAILED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr,
                              SHGFP_TYPE_CURRENT, local_app_data))) {
    return false;
  }

  const fs::path app_directory =
      fs::path(local_app_data) / L"BrowserCtrl";
  const fs::path extension_directory = app_directory / L"Extensions";
  std::error_code error;
  fs::create_directories(extension_directory, error);
  if (error) return false;
  extension_directory_ = extension_directory.wstring();

  for (fs::directory_iterator it(extension_directory, error), end;
       !error && it != end; it.increment(error)) {
    if (!it->is_directory(error) || error) continue;
    const fs::path path = it->path();
    const DWORD attributes = GetFileAttributesW(path.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES ||
        (attributes & FILE_ATTRIBUTE_REPARSE_POINT) || !HasManifest(path)) {
      continue;
    }

    const bool enabled =
        !fs::exists(path / L".browserctrl-disabled", error) && !error;
    error.clear();
    ExtensionInfo info;
    info.name = path.filename().wstring();
    info.directory = path.wstring();
    info.enabled = enabled;
    discovered_extensions_.push_back(std::move(info));

  }
  if (error) return false;
  std::sort(discovered_extensions_.begin(), discovered_extensions_.end(),
      [](const ExtensionInfo& left, const ExtensionInfo& right) {
        return _wcsicmp(left.name.c_str(), right.name.c_str()) < 0;
      });
  for (const auto& extension : discovered_extensions_) {
    if (!extension.enabled) continue;
    if (!load_extension_argument_.empty()) load_extension_argument_ += L",";
    load_extension_argument_ += extension.directory;
  }
  return true;
}

bool ExtensionManager::InstallFromDirectory(
    const std::wstring& source_directory) {
  const fs::path source(source_directory);
  std::error_code error;
  if (!fs::is_directory(source, error) || error || !HasManifest(source) ||
      ContainsReparsePoint(source) || !IsSafeExtensionName(source.filename())) {
    return false;
  }

  if (extension_directory_.empty() && !DiscoverInstalled()) return false;
  if (IsWithinDirectory(source, fs::path(extension_directory_))) return false;
  const fs::path destination =
      fs::path(extension_directory_) / source.filename();
  if (fs::exists(destination, error) || error) return false;

  fs::copy(source, destination, fs::copy_options::recursive, error);
  if (error) {
    std::error_code cleanup_error;
    fs::remove_all(destination, cleanup_error);
    return false;
  }
  return DiscoverInstalled();
}

bool ExtensionManager::IsManagedExtension(
    const std::wstring& extension_directory) const {
  for (const auto& extension : discovered_extensions_) {
    if (_wcsicmp(extension.directory.c_str(), extension_directory.c_str()) == 0)
      return true;
  }
  return false;
}

bool ExtensionManager::SetEnabled(
    const std::wstring& extension_directory, bool enabled) {
  if (!IsManagedExtension(extension_directory)) return false;
  const fs::path marker = fs::path(extension_directory) / L".browserctrl-disabled";
  std::error_code error;
  if (enabled) {
    fs::remove(marker, error);
  } else {
    HANDLE file = CreateFileW(marker.c_str(), GENERIC_WRITE, 0, nullptr,
                              CREATE_ALWAYS, FILE_ATTRIBUTE_HIDDEN, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    CloseHandle(file);
  }
  if (error) return false;
  return DiscoverInstalled();
}

bool ExtensionManager::Remove(const std::wstring& extension_directory) {
  if (!IsManagedExtension(extension_directory)) return false;

  // Move removed extensions outside the startup scan instead of deleting
  // files that the running Chromium process may still have open.
  const fs::path app_directory =
      fs::path(extension_directory_).parent_path();
  const fs::path removed_directory = app_directory / L"RemovedExtensions";
  std::error_code error;
  fs::create_directories(removed_directory, error);
  if (error) return false;

  const fs::path source(extension_directory);
  const fs::path destination = removed_directory / source.filename();
  if (fs::exists(destination, error) || error) return false;
  fs::rename(source, destination, error);
  if (error) return false;
  return DiscoverInstalled();
}

const std::wstring& ExtensionManager::GetExtensionDirectory() const {
  return extension_directory_;
}

const std::wstring& ExtensionManager::GetLoadExtensionArgument() const {
  return load_extension_argument_;
}

const std::vector<ExtensionInfo>& ExtensionManager::GetExtensions() const {
  return discovered_extensions_;
}

}  // namespace BrowserCtrl::Extensions
