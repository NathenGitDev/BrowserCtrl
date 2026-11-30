#include "windows_vpn_provider.h"

#include <windows.h>
#include <ras.h>
#include <rasdlg.h>
#include <shellapi.h>

#include <algorithm>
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

bool IsVpnEntry(const std::wstring& entry_name) {
  DWORD bytes = 0;
  const DWORD size_result = RasGetEntryPropertiesW(
      nullptr, entry_name.c_str(), nullptr, &bytes, nullptr, nullptr);
  if (size_result != ERROR_BUFFER_TOO_SMALL || bytes < sizeof(RASENTRYW))
    return false;

  std::vector<BYTE> storage(bytes);
  auto* entry = reinterpret_cast<RASENTRYW*>(storage.data());
  entry->dwSize = sizeof(RASENTRYW);
  const DWORD result = RasGetEntryPropertiesW(
      nullptr, entry_name.c_str(), entry, &bytes, nullptr, nullptr);
  if (result != ERROR_SUCCESS) return false;

  return entry->dwVpnStrategy != VS_Default &&
         lstrcmpiW(entry->szDeviceType, RASDT_Vpn) == 0;
}

}  // namespace

std::vector<std::wstring> GetConfiguredVpnEntries() {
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

  std::vector<std::wstring> vpn_entries;
  for (DWORD i = 0; i < entry_count; ++i) {
    std::wstring name(entries[i].szEntryName);
    if (!name.empty() && IsVpnEntry(name))
      vpn_entries.emplace_back(std::move(name));
  }
  return vpn_entries;
}

std::vector<std::wstring> GetActiveConnections() {
  std::vector<std::wstring> active;
  for (const auto& connection : EnumerateConnections()) {
    if (lstrcmpiW(connection.szDeviceType, RASDT_Vpn) == 0 &&
        connection.szEntryName[0] != L'\0') {
      active.emplace_back(connection.szEntryName);
    }
  }
  return active;
}

bool ConnectEntry(const std::wstring& entry_name, HWND owner,
                  DWORD* error_code) {
  if (error_code) *error_code = ERROR_INVALID_PARAMETER;
  if (entry_name.empty()) return false;

  RASDIALDLG dialog{};
  dialog.dwSize = sizeof(dialog);
  dialog.hwndOwner = owner;
  const BOOL connected = RasDialDlgW(
      nullptr, entry_name.c_str(), nullptr, &dialog);
  if (error_code)
    *error_code = connected ? ERROR_SUCCESS : dialog.dwError;
  return connected != FALSE;
}

bool DisconnectEntry(const std::wstring& entry_name, DWORD* error_code) {
  if (error_code) *error_code = ERROR_NOT_FOUND;
  if (entry_name.empty()) return false;

  for (const auto& connection : EnumerateConnections()) {
    if (lstrcmpiW(connection.szDeviceType, RASDT_Vpn) == 0 &&
        lstrcmpiW(connection.szEntryName, entry_name.c_str()) == 0) {
      const DWORD result = RasHangUpW(connection.hrasconn);
      if (error_code) *error_code = result;
      return result == ERROR_SUCCESS;
    }
  }
  return false;
}

std::wstring GetErrorText(DWORD error_code) {
  if (error_code == ERROR_SUCCESS) return L"The operation completed successfully.";
  wchar_t message[512]{};
  if (RasGetErrorStringW(error_code, message,
                         static_cast<DWORD>(sizeof(message) / sizeof(message[0]))) ==
      ERROR_SUCCESS) {
    return message;
  }
  return L"Windows RAS error " + std::to_wstring(error_code) + L".";
}

bool OpenSettings() {
  const auto result = reinterpret_cast<INT_PTR>(ShellExecuteW(
      nullptr, L"open", L"ms-settings:network-vpn",
      nullptr, nullptr, SW_SHOWNORMAL));
  return result > 32;
}

}  // namespace BrowserCtrl::Vpn::WindowsProvider
