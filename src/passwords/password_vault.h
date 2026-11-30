#pragma once

#include <string>
#include <vector>

namespace BrowserCtrl::Passwords {

struct PasswordEntry {
  std::wstring id;
  std::wstring title;
  std::wstring website;
  std::wstring username;
  std::wstring password;
  std::wstring notes;
};

// Stores vault records in a DPAPI-protected file tied to the current Windows
// user. Plaintext records exist only while the vault is loaded in memory.
class PasswordVault {
 public:
  explicit PasswordVault(std::wstring file_path);
  ~PasswordVault();

  bool Load(std::wstring* error = nullptr);
  bool Save(std::wstring* error = nullptr);
  void Lock();

  bool IsLoaded() const;
  const std::vector<PasswordEntry>& GetEntries() const;

  bool Add(const PasswordEntry& entry);
  bool Update(const PasswordEntry& entry);
  bool Remove(const std::wstring& id);

 private:
  std::wstring file_path_;
  std::vector<PasswordEntry> entries_;
  bool loaded_ = false;
};

}  // namespace BrowserCtrl::Passwords
