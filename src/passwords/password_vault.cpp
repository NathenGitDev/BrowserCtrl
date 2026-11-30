#include "password_vault.h"

#include <windows.h>
#include <dpapi.h>
#include <objbase.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace BrowserCtrl::Passwords {
namespace {

constexpr char kMagic[] = "NSPVLT01";
constexpr size_t kMaximumVaultBytes = 4 * 1024 * 1024;
constexpr uint32_t kMaximumEntries = 2000;
constexpr uint32_t kMaximumFieldCharacters = 32768;
constexpr wchar_t kEntropyText[] = L"Northstar password vault v1";

void SetError(std::wstring* error, const wchar_t* message) {
  if (error) *error = message;
}

template <typename T>
void AppendValue(std::vector<BYTE>& output, T value) {
  const auto* bytes = reinterpret_cast<const BYTE*>(&value);
  output.insert(output.end(), bytes, bytes + sizeof(T));
}

void AppendString(std::vector<BYTE>& output, const std::wstring& value) {
  const auto length = static_cast<uint32_t>(value.size());
  AppendValue(output, length);
  const auto* bytes = reinterpret_cast<const BYTE*>(value.data());
  output.insert(output.end(), bytes,
                bytes + value.size() * sizeof(wchar_t));
}

bool ReadValue(const std::vector<BYTE>& input, size_t& offset,
               uint32_t& value) {
  if (offset > input.size() || input.size() - offset < sizeof(value))
    return false;
  std::memcpy(&value, input.data() + offset, sizeof(value));
  offset += sizeof(value);
  return true;
}

bool ReadString(const std::vector<BYTE>& input, size_t& offset,
                std::wstring& value) {
  uint32_t length = 0;
  if (!ReadValue(input, offset, length) ||
      length > kMaximumFieldCharacters) return false;
  const size_t byte_count = static_cast<size_t>(length) * sizeof(wchar_t);
  if (offset > input.size() || input.size() - offset < byte_count)
    return false;
  value.assign(reinterpret_cast<const wchar_t*>(input.data() + offset),
               length);
  offset += byte_count;
  return true;
}

bool Serialize(const std::vector<PasswordEntry>& entries,
               std::vector<BYTE>& output) {
  if (entries.size() > kMaximumEntries) return false;
  output.assign(reinterpret_cast<const BYTE*>(kMagic),
                reinterpret_cast<const BYTE*>(kMagic) + sizeof(kMagic) - 1);
  AppendValue(output, static_cast<uint32_t>(entries.size()));
  for (const auto& entry : entries) {
    const std::wstring* fields[] = {
        &entry.id, &entry.title, &entry.website,
        &entry.username, &entry.password, &entry.notes};
    for (const auto* field : fields) {
      if (field->size() > kMaximumFieldCharacters) return false;
      AppendString(output, *field);
      if (output.size() > kMaximumVaultBytes) return false;
    }
  }
  return output.size() <= kMaximumVaultBytes;
}

bool Deserialize(const std::vector<BYTE>& input,
                 std::vector<PasswordEntry>& entries) {
  if (input.size() < sizeof(kMagic) - 1 + sizeof(uint32_t) ||
      std::memcmp(input.data(), kMagic, sizeof(kMagic) - 1) != 0)
    return false;
  size_t offset = sizeof(kMagic) - 1;
  uint32_t count = 0;
  if (!ReadValue(input, offset, count) || count > kMaximumEntries)
    return false;

  std::vector<PasswordEntry> parsed;
  parsed.reserve(count);
  for (uint32_t i = 0; i < count; ++i) {
    PasswordEntry entry;
    std::wstring* fields[] = {
        &entry.id, &entry.title, &entry.website,
        &entry.username, &entry.password, &entry.notes};
    for (auto* field : fields) {
      if (!ReadString(input, offset, *field)) return false;
    }
    if (entry.id.empty() || entry.title.empty()) return false;
    parsed.push_back(std::move(entry));
  }
  if (offset != input.size()) return false;
  entries = std::move(parsed);
  return true;
}

bool Protect(const std::vector<BYTE>& plaintext,
             std::vector<BYTE>& encrypted) {
  DATA_BLOB input{};
  input.pbData = const_cast<BYTE*>(plaintext.data());
  input.cbData = static_cast<DWORD>(plaintext.size());
  DATA_BLOB entropy{};
  entropy.pbData = reinterpret_cast<BYTE*>(
      const_cast<wchar_t*>(kEntropyText));
  entropy.cbData = static_cast<DWORD>(sizeof(kEntropyText));
  DATA_BLOB output{};
  if (!CryptProtectData(&input, L"Northstar password vault", &entropy,
                        nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN,
                        &output)) return false;
  encrypted.assign(output.pbData, output.pbData + output.cbData);
  SecureZeroMemory(output.pbData, output.cbData);
  LocalFree(output.pbData);
  return true;
}

bool Unprotect(const std::vector<BYTE>& encrypted,
               std::vector<BYTE>& plaintext) {
  DATA_BLOB input{};
  input.pbData = const_cast<BYTE*>(encrypted.data());
  input.cbData = static_cast<DWORD>(encrypted.size());
  DATA_BLOB entropy{};
  entropy.pbData = reinterpret_cast<BYTE*>(
      const_cast<wchar_t*>(kEntropyText));
  entropy.cbData = static_cast<DWORD>(sizeof(kEntropyText));
  DATA_BLOB output{};
  if (!CryptUnprotectData(&input, nullptr, &entropy, nullptr, nullptr,
                          CRYPTPROTECT_UI_FORBIDDEN, &output)) return false;
  if (output.cbData > kMaximumVaultBytes) {
    SecureZeroMemory(output.pbData, output.cbData);
    LocalFree(output.pbData);
    return false;
  }
  plaintext.assign(output.pbData, output.pbData + output.cbData);
  SecureZeroMemory(output.pbData, output.cbData);
  LocalFree(output.pbData);
  return true;
}

bool ReadFileBytes(const std::wstring& path, std::vector<BYTE>& bytes,
                   DWORD& error_code) {
  HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ,
                            nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL,
                            nullptr);
  if (file == INVALID_HANDLE_VALUE) {
    error_code = GetLastError();
    return false;
  }
  LARGE_INTEGER size{};
  if (!GetFileSizeEx(file, &size) || size.QuadPart <= 0 ||
      size.QuadPart > static_cast<LONGLONG>(kMaximumVaultBytes)) {
    error_code = ERROR_FILE_TOO_LARGE;
    CloseHandle(file);
    return false;
  }
  bytes.resize(static_cast<size_t>(size.QuadPart));
  DWORD read = 0;
  const bool ok = ReadFile(file, bytes.data(),
                           static_cast<DWORD>(bytes.size()), &read, nullptr) &&
                  read == bytes.size();
  error_code = ok ? ERROR_SUCCESS : GetLastError();
  CloseHandle(file);
  return ok;
}

bool WriteFileAtomically(const std::wstring& path,
                         const std::vector<BYTE>& bytes) {
  const std::wstring temporary = path + L".tmp";
  HANDLE file = CreateFileW(temporary.c_str(), GENERIC_WRITE, 0, nullptr,
                            CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (file == INVALID_HANDLE_VALUE) return false;
  DWORD written = 0;
  const bool wrote = WriteFile(file, bytes.data(),
                               static_cast<DWORD>(bytes.size()),
                               &written, nullptr) &&
                     written == bytes.size();
  const bool flushed = wrote && FlushFileBuffers(file);
  CloseHandle(file);
  if (!flushed) {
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

std::wstring CreateIdentifier() {
  GUID guid{};
  if (FAILED(CoCreateGuid(&guid))) return {};
  wchar_t buffer[40]{};
  if (StringFromGUID2(guid, buffer, static_cast<int>(std::size(buffer))) <= 0)
    return {};
  return buffer;
}

}  // namespace

PasswordVault::PasswordVault(std::wstring file_path)
    : file_path_(std::move(file_path)) {}

PasswordVault::~PasswordVault() {
  Lock();
}

bool PasswordVault::Load(std::wstring* error) {
  Lock();
  if (file_path_.empty()) {
    SetError(error, L"The password vault path is unavailable.");
    return false;
  }

  std::vector<BYTE> encrypted;
  DWORD read_error = ERROR_SUCCESS;
  if (!ReadFileBytes(file_path_, encrypted, read_error)) {
    if (read_error == ERROR_FILE_NOT_FOUND || read_error == ERROR_PATH_NOT_FOUND) {
      loaded_ = true;
      return true;
    }
    SetError(error, L"The password vault file could not be read.");
    return false;
  }

  std::vector<BYTE> plaintext;
  if (!Unprotect(encrypted, plaintext)) {
    SetError(error, L"Windows could not decrypt this vault for the current user.");
    return false;
  }
  const bool valid = Deserialize(plaintext, entries_);
  if (!plaintext.empty()) SecureZeroMemory(plaintext.data(), plaintext.size());
  if (!valid) {
    entries_.clear();
    SetError(error, L"The password vault is invalid or damaged.");
    return false;
  }
  loaded_ = true;
  return true;
}

bool PasswordVault::Save(std::wstring* error) {
  if (!loaded_) {
    SetError(error, L"Open the password vault before saving changes.");
    return false;
  }
  std::vector<BYTE> plaintext;
  std::vector<BYTE> encrypted;
  if (!Serialize(entries_, plaintext) || !Protect(plaintext, encrypted)) {
    if (!plaintext.empty()) SecureZeroMemory(plaintext.data(), plaintext.size());
    SetError(error, L"Windows could not encrypt the password vault.");
    return false;
  }
  SecureZeroMemory(plaintext.data(), plaintext.size());
  const bool saved = encrypted.size() <= kMaximumVaultBytes &&
                     WriteFileAtomically(file_path_, encrypted);
  if (!encrypted.empty()) SecureZeroMemory(encrypted.data(), encrypted.size());
  if (!saved) SetError(error, L"The encrypted password vault could not be saved.");
  return saved;
}

void PasswordVault::Lock() {
  for (auto& entry : entries_) {
    if (!entry.password.empty())
      SecureZeroMemory(entry.password.data(),
                       entry.password.size() * sizeof(wchar_t));
    if (!entry.notes.empty())
      SecureZeroMemory(entry.notes.data(),
                       entry.notes.size() * sizeof(wchar_t));
    if (!entry.username.empty())
      SecureZeroMemory(entry.username.data(),
                       entry.username.size() * sizeof(wchar_t));
  }
  entries_.clear();
  loaded_ = false;
}

bool PasswordVault::IsLoaded() const { return loaded_; }

const std::vector<PasswordEntry>& PasswordVault::GetEntries() const {
  return entries_;
}

bool PasswordVault::Add(const PasswordEntry& source) {
  if (!loaded_ || source.title.empty() ||
      entries_.size() >= kMaximumEntries) return false;
  PasswordEntry entry = source;
  if (entry.id.empty()) entry.id = CreateIdentifier();
  if (entry.id.empty()) return false;
  if (std::any_of(entries_.begin(), entries_.end(),
      [&entry](const PasswordEntry& item) { return item.id == entry.id; }))
    return false;
  entries_.push_back(std::move(entry));
  return true;
}

bool PasswordVault::Update(const PasswordEntry& entry) {
  if (!loaded_ || entry.id.empty() || entry.title.empty()) return false;
  const auto found = std::find_if(entries_.begin(), entries_.end(),
      [&entry](const PasswordEntry& item) { return item.id == entry.id; });
  if (found == entries_.end()) return false;
  if (!found->password.empty())
    SecureZeroMemory(found->password.data(), found->password.size() * sizeof(wchar_t));
  if (!found->notes.empty())
    SecureZeroMemory(found->notes.data(), found->notes.size() * sizeof(wchar_t));
  if (!found->username.empty())
    SecureZeroMemory(found->username.data(), found->username.size() * sizeof(wchar_t));
  *found = entry;
  return true;
}

bool PasswordVault::Remove(const std::wstring& id) {
  if (!loaded_ || id.empty()) return false;
  const auto found = std::find_if(entries_.begin(), entries_.end(),
      [&id](const PasswordEntry& item) { return item.id == id; });
  if (found == entries_.end()) return false;
  if (!found->password.empty())
    SecureZeroMemory(found->password.data(),
                     found->password.size() * sizeof(wchar_t));
  if (!found->notes.empty())
    SecureZeroMemory(found->notes.data(),
                     found->notes.size() * sizeof(wchar_t));
  if (!found->username.empty())
    SecureZeroMemory(found->username.data(),
                     found->username.size() * sizeof(wchar_t));
  entries_.erase(found);
  return true;
}

}  // namespace BrowserCtrl::Passwords
