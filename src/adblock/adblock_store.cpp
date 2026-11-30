#include "adblock_store.h"

#include <windows.h>

#include <algorithm>
#include <string>

#include "adblock_rules.h"

namespace BrowserCtrl::AdBlock {
namespace {
constexpr DWORD kMaximumFileBytes = 64 * 1024;
constexpr size_t kMaximumRulesPerList = 2048;

void AddUnique(std::vector<std::wstring>& domains, const std::wstring& domain) {
  if (domains.size() < kMaximumRulesPerList &&
      std::find(domains.begin(), domains.end(), domain) == domains.end()) {
    domains.push_back(domain);
  }
}

}  // namespace

bool RuleStore::Load(const std::wstring& path,
                     std::vector<std::wstring>& blocked,
                     std::vector<std::wstring>& allowed,
                     bool& enabled) const {
  blocked.clear();
  allowed.clear();
  enabled = true;
  if (path.empty()) return false;

  HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ,
                            nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (file == INVALID_HANDLE_VALUE) return GetLastError() == ERROR_FILE_NOT_FOUND;

  LARGE_INTEGER size{};
  if (!GetFileSizeEx(file, &size) || size.QuadPart < 0 ||
      size.QuadPart > kMaximumFileBytes) {
    CloseHandle(file);
    return false;
  }

  std::string data(static_cast<size_t>(size.QuadPart), '\0');
  DWORD read = 0;
  const BOOL read_ok = data.empty() ||
      ReadFile(file, data.data(), static_cast<DWORD>(data.size()), &read, nullptr);
  CloseHandle(file);
  if (!read_ok || read != data.size()) return false;

  size_t start = 0;
  while (start < data.size()) {
    const size_t end = data.find('\n', start);
    const size_t line_end = end == std::string::npos ? data.size() : end;
    std::string line = data.substr(start, line_end - start);
    if (!line.empty() && line.back() == '\r') line.pop_back();
    start = end == std::string::npos ? data.size() : end + 1;
    if (line.empty() || line[0] == '#') continue;

    const size_t separator = line.find(' ');
    if (separator == std::string::npos) continue;
    const std::string kind = line.substr(0, separator);
    const std::string value = line.substr(separator + 1);
    if (kind == "enabled") {
      if (value == "0") enabled = false;
      else if (value == "1") enabled = true;
      continue;
    }
    if (value.empty() || value.size() > 253) continue;
    std::wstring wide(value.begin(), value.end());
    const std::wstring normalized = Rules::NormalizeDomain(wide);
    if (normalized.empty()) continue;
    if (kind == "block") AddUnique(blocked, normalized);
    else if (kind == "allow") AddUnique(allowed, normalized);
  }
  return true;
}

bool RuleStore::Save(const std::wstring& path,
                     const std::vector<std::wstring>& blocked,
                     const std::vector<std::wstring>& allowed,
                     bool enabled) const {
  if (path.empty() || blocked.size() > kMaximumRulesPerList ||
      allowed.size() > kMaximumRulesPerList) return false;

  std::string data = "# Northstar ad-block settings and custom domain rules.\\n";
  data += enabled ? "enabled 1\\n" : "enabled 0\\n";
  const auto append = [&data](const char* kind,
                              const std::vector<std::wstring>& domains) {
    for (const auto& domain : domains) {
      const std::wstring normalized = Rules::NormalizeDomain(domain);
      if (normalized.empty()) continue;
      data += kind;
      data += ' ';
      for (wchar_t ch : normalized) {
        if (ch > 0x7f) return false;
        data += static_cast<char>(ch);
      }
      data += '\n';
      if (data.size() > kMaximumFileBytes) return false;
    }
    return true;
  };
  if (!append("block", blocked) || !append("allow", allowed)) return false;

  const std::wstring temporary = path + L".tmp";
  HANDLE file = CreateFileW(temporary.c_str(), GENERIC_WRITE, 0, nullptr,
                            CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (file == INVALID_HANDLE_VALUE) return false;
  DWORD written = 0;
  const BOOL write_ok = WriteFile(file, data.data(),
      static_cast<DWORD>(data.size()), &written, nullptr) &&
      written == data.size() && FlushFileBuffers(file);
  CloseHandle(file);
  if (!write_ok) {
    DeleteFileW(temporary.c_str());
    return false;
  }
  if (!MoveFileExW(temporary.c_str(), path.c_str(),
                   MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
    DeleteFileW(temporary.c_str());
    return false;
  }
  return true;
}

}  // namespace BrowserCtrl::AdBlock
