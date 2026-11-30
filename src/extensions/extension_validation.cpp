#include "extension_validation.h"

#include <windows.h>
#include "include/cef_parser.h"
#include "include/cef_values.h"

#include <cwchar>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>

namespace BrowserCtrl::Extensions {
namespace fs = std::filesystem;
namespace {
constexpr std::uintmax_t kMaximumManifestBytes = 1024 * 1024;
}

bool ReadManifestInfo(const fs::path& directory,
                      ExtensionManifestInfo& info) {
  info = {};
  const fs::path manifest_path = directory / L"manifest.json";
  std::error_code error;
  if (!fs::is_regular_file(manifest_path, error) || error) return false;
  const auto size = fs::file_size(manifest_path, error);
  if (error || size == 0 || size > kMaximumManifestBytes) return false;

  std::ifstream stream(manifest_path, std::ios::binary);
  if (!stream) return false;
  const std::string json((std::istreambuf_iterator<char>(stream)),
                         std::istreambuf_iterator<char>());
  if (stream.bad() || json.size() != size) return false;

  CefRefPtr<CefValue> parsed =
      CefParseJSON(json.data(), json.size(), JSON_PARSER_RFC);
  if (!parsed || parsed->GetType() != VTYPE_DICTIONARY) return false;
  CefRefPtr<CefDictionaryValue> manifest = parsed->GetDictionary();
  if (!manifest || manifest->GetType("manifest_version") != VTYPE_INT ||
      manifest->GetType("name") != VTYPE_STRING ||
      manifest->GetType("version") != VTYPE_STRING) return false;

  info.manifest_version = manifest->GetInt("manifest_version");
  info.name = manifest->GetString("name").ToWString();
  info.version = manifest->GetString("version").ToWString();
  if ((info.manifest_version != 2 && info.manifest_version != 3) ||
      info.name.empty() || info.version.empty()) return false;

  CefRefPtr<CefDictionaryValue> background =
      manifest->GetDictionary("background");
  info.has_service_worker = background &&
      background->GetType("service_worker") == VTYPE_STRING &&
      !background->GetString("service_worker").empty();
  return true;
}

bool HasManifest(const fs::path& directory) {
  ExtensionManifestInfo info;
  return ReadManifestInfo(directory, info);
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
