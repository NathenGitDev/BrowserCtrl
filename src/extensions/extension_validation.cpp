#include "extension_validation.h"

#include <windows.h>

#include <cwchar>
#include <string>
#include <system_error>

namespace BrowserCtrl::Extensions {
namespace fs = std::filesystem;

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
  const std::wstring candidate_path =
      fs::weakly_canonical(candidate, error).wstring();
  if (error) return true;
  const std::wstring parent_path =
      fs::weakly_canonical(parent, error).wstring();
  if (error || candidate_path.size() < parent_path.size()) return true;
  if (_wcsnicmp(candidate_path.c_str(), parent_path.c_str(),
                parent_path.size()) != 0) return false;
  return candidate_path.size() == parent_path.size() ||
         candidate_path[parent_path.size()] == L'\\' ||
         candidate_path[parent_path.size()] == L'/';
}

}  // namespace BrowserCtrl::Extensions
