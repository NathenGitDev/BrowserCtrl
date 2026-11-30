#include "profile_paths.h"

#include <windows.h>
#include <shlobj.h>

namespace BrowserCtrl::Profile {

bool CreateProfilePaths(ProfilePaths& paths) {
  wchar_t local_app_data[MAX_PATH]{};
  if (FAILED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr,
                              SHGFP_TYPE_CURRENT, local_app_data))) {
    return false;
  }

  paths.root_directory = local_app_data;
  paths.root_directory += L"\\BrowserCtrl";
  if (!CreateDirectoryW(paths.root_directory.c_str(), nullptr) &&
      GetLastError() != ERROR_ALREADY_EXISTS) {
    return false;
  }

  paths.profile_file = paths.root_directory + L"\\profile.ini";
  paths.cache_directory = paths.root_directory + L"\\Cache";
  if (!CreateDirectoryW(paths.cache_directory.c_str(), nullptr) &&
      GetLastError() != ERROR_ALREADY_EXISTS) {
    return false;
  }
  return true;
}

}  // namespace BrowserCtrl::Profile
