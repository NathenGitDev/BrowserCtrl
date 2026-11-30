#include "windows_vpn_provider.h"

#include <windows.h>
#include <ras.h>
#include <rasdlg.h>
#include <shellapi.h>

#include <algorithm>
#include <utility>
#include <vector>

namespace BrowserCtrl::Vpn::WindowsProvider {
namespace {

std::vector<RASCONNW> EnumerateConnections() {
  DWORD buffer_bytes = 0;
  DWORD connection_count = 0;
  const DWORD initial = RasEnumConnectionsW(
      nullptr, &buffer_bytes, &connection_count);
  if (initial != ERROR_BUFFER_TOO_SMALL || buffer_bytes < sizeof(RASCONNW))
    return {};

  std::vector<RASCONNW> connections(
      (buffer_bytes + sizeof(RASCONNW) - 1) / sizeof(RASCONNW));
  for (auto& connection : connections)
    connection.dwSize = sizeof(RASCONNW);

  DWORD actual_bytes = static_cast<DWORD>(
      connections.size() * sizeof(RASCONNW));
  const DWORD result = RasEnumConnectionsW(
      connections.data(), &actual_bytes, &connection_count);
  if (result != ERROR_SUCCESS) return {};

  if (connection_count > connections.size())
    connection_count = static_cast<DWORD>(connections.size());
  connections.resize(connection_count);
  return connections;
}

bool IsVpnEntry(const std::wstring& entry_name,
                const std::wstring& phonebook_path) {
  DWORD bytes = 0;
  const DWORD size_result = RasGetEntryPropertiesW(
      phonebook_path.empty() ? nullptr : phonebook_path.c_str(),
      entry_name.c_str(), nullptr, &bytes, nullptr, nullptr);
  if (size_result != ERROR_BUFFER_TOO_SMALL || bytes < sizeof(RASENTRYW))
    return false;

  std::vector<BYTE> storage(bytes);
  auto* entry = reinterpret_cast<RASENTRYW*>(storage.data());
  entry->dwSize = sizeof(RASENTRYW);
  const DWORD result = RasGetEntryPropertiesW(
      phonebook_path.empty() ? nullptr : phonebook_path.c_str(),
      entry_name.c_str(), entry, &bytes, nullptr, nullptr);
  if (result != ERROR_SUCCESS) return false;

  return lstrcmpiW(entry->szDeviceType, RASDT_Vpn) == 0;
}

}  // namespace

std::vector<VpnProfile> GetConfiguredVpnEntries() {
  DWORD buffer_bytes = 0;
  DWORD entry_count = 0;
  const DWORD initial = RasEnumEntriesW(
      nullptr, nullptr, nullptr, &buffer_bytes, &entry_count);
  if (initial != ERROR_BUFFER_TOO_SMALL ||
      buffer_bytes < sizeof(RASENTRYNAMEW)) {
    return {};
  }

  std::vector<RASENTRYNAMEW> entries(
      (buffer_bytes + sizeof(RASENTRYNAMEW) - 1) / sizeof(RASENTRYNAMEW));
  if (entries.empty()) return {};
  entries.front().dwSize = sizeof(RASENTRYNAMEW);

  DWORD actual_bytes = static_cast<DWORD>(
      entries.size() * sizeof(RASENTRYNAMEW));
  const DWORD result = RasEnumEntriesW(
      nullptr, nullptr, entries.data(), &actual_bytes, &entry_count);
  if (result != ERROR_SUCCESS) return {};

  if (entry_count > entries.size())
    entry_count = static_cast<DWORD>(entries.size());

  std::vector<VpnProfile> vpn_entries;
  for (DWORD i = 0; i < entry_count; ++i) {
    VpnProfile profile{entries[i].szEntryName, entries[i].szPhonebookPath};
    if (!profile.name.empty() &&
        IsVpnEntry(profile.name, profile.phonebook_path)) {
      vpn_entries.emplace_back(std::move(profile));
    }
  }
  return vpn_entries;
}

std::vector<VpnConnection> GetActiveConnections() {
  std::vector<VpnConnection> active;
  for (const auto& connection : EnumerateConnections()) {
    if (lstrcmpiW(connection.szDeviceType, RASDT_Vpn) == 0 &&
        connection.szEntryName[0] != L'\\0') {
      active.push_back(VpnConnection{connection.szEntryName,
                                     connection.szPhonebook});
    }
  }
  return active;
}

bool ConnectEntry(const VpnProfile& profile, HWND owner,
                  DWORD* error_code) {
  if (error_code) *error_code = ERROR_INVALID_PARAMETER;
  if (profile.name.empty()) return false;

  RASDIALDLG dialog{};
  dialog.dwSize = sizeof(dialog);
  dialog.hwndOwner = owner;
  const BOOL connected = RasDialDlgW(
      profile.phonebook_path.empty() ? nullptr : profile.phonebook_path.c_str(),
      profile.name.c_str(), nullptr, &dialog);
  if (error_code)
    *error_code = connected ? ERROR_SUCCESS : dialog.dwError;
  return connected != FALSE;
}

bool DisconnectEntry(const VpnProfile& profile, DWORD* error_code) {
  if (error_code) *error_code = ERROR_NOT_FOUND;
  if (profile.name.empty()) {
    if (error_code) *error_code = ERROR_INVALID_PARAMETER;
    return false;
  }

  for (const auto& connection : EnumerateConnections()) {
    const bool same_name =
        lstrcmpiW(connection.szEntryName, profile.name.c_str()) == 0;
    const bool same_phonebook =
        lstrcmpiW(connection.szPhonebook, profile.phonebook_path.c_str()) == 0;
    if (lstrcmpiW(connection.szDeviceType, RASDT_Vpn) == 0 &&
        same_name && same_phonebook) {
      const DWORD result = RasHangUpW(connection.hrasconn);
      if (error_code) *error_code = result;
      return result == ERROR_SUCCESS;
    }
  }
  return false;
}

std::wstring GetErrorText(DWORD error_code) {
  if (error_code == ERROR_SUCCESS)
    return L"The operation completed successfully.";
  if (error_code == ERROR_CANCELLED)
    return L"The operation was canceled.";

  wchar_t message[512]{};
  DWORD result = RasGetErrorStringW(
      error_code, message,
      static_cast<DWORD>(sizeof(message) / sizeof(message[0])));
  if (result != ERROR_SUCCESS) {
    message[0] = L'\\0';
    FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                   nullptr, error_code, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
                   message, static_cast<DWORD>(sizeof(message) / sizeof(message[0])),
                   nullptr);
  }

  std::wstring description(message);
  while (!description.empty() &&
         (description.back() == L'\\r' || description.back() == L'\\n' ||
          description.back() == L' ')) {
    description.pop_back();
  }
  if (description.empty()) description = L"Windows returned an unspecified error.";
  return description + L" (error " + std::to_wstring(error_code) + L").";
}

bool OpenSettings() {
  const auto result = reinterpret_cast<INT_PTR>(ShellExecuteW(
      nullptr, L"open", L"ms-settings:network-vpn",
      nullptr, nullptr, SW_SHOWNORMAL));
  return result > 32;
}

}  // namespace BrowserCtrl::Vpn::WindowsProvider
