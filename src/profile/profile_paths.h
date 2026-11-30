#pragma once

#include <string>

namespace BrowserCtrl::Profile {

struct ProfilePaths {
  std::wstring root_directory;
  std::wstring profile_file;
  std::wstring cache_directory;
};

// Resolves and creates BrowserCtrl's persistent profile directories.
bool CreateProfilePaths(ProfilePaths& paths);

}  // namespace BrowserCtrl::Profile
