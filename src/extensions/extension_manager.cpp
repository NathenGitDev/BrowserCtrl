#include "extension_manager.h"

#include <windows.h>
#include <shlobj.h>

#include <cwchar>
#include <string>

namespace BrowserCtrl::Extensions {

bool ExtensionManager::DiscoverInstalled() {
  discovered_extensions_.clear();
  load_extension_argument_.clear();

  wchar_t local_app_data[MAX_PATH]{};
  if (FAILED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr,
                              SHGFP_TYPE_CURRENT, local_app_data))) {
    return false;
  }

  const std::wstring app_directory =
      std::wstring(local_app_data) + L"\\BrowserCtrl";
  extension_directory_ = app_directory + L"\\Extensions";
  CreateDirectoryW(app_directory.c_str(), nullptr);
  CreateDirectoryW(extension_directory_.c_str(), nullptr);

  WIN32_FIND_DATAW entry{};
  const std::wstring pattern = extension_directory_ + L"\\*";
  HANDLE search = FindFirstFileW(pattern.c_str(), &entry);
  if (search == INVALID_HANDLE_VALUE) return true;

  do {
    if (!(entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
        wcscmp(entry.cFileName, L".") == 0 ||
        wcscmp(entry.cFileName, L"..") == 0) {
      continue;
    }

    const std::wstring extension_path =
        extension_directory_ + L"\\" + entry.cFileName;
    const std::wstring manifest_path = extension_path + L"\\manifest.json";
    const DWORD attributes = GetFileAttributesW(manifest_path.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES ||
        (attributes & FILE_ATTRIBUTE_DIRECTORY)) {
      continue;
    }

    if (!load_extension_argument_.empty()) load_extension_argument_ += L",";
    load_extension_argument_ += extension_path;
    discovered_extensions_.push_back(extension_path);
  } while (FindNextFileW(search, &entry));

  FindClose(search);
  return true;
}

const std::wstring& ExtensionManager::GetExtensionDirectory() const {
  return extension_directory_;
}

const std::wstring& ExtensionManager::GetLoadExtensionArgument() const {
  return load_extension_argument_;
}

std::size_t ExtensionManager::GetDiscoveredCount() const {
  return discovered_extensions_.size();
}

}  // namespace BrowserCtrl::Extensions
