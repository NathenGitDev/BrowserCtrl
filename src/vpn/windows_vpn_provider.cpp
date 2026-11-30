#include "windows_vpn_provider.h"

#include <windows.h>
#include <ras.h>
#include <shellapi.h>

#include <vector>

namespace BrowserCtrl::Vpn::WindowsProvider {

std::vector<std::wstring> GetActiveConnections() {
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

  std::vector<std::wstring> active;
  const DWORD safe_count = static_cast<DWORD>(connections.size());
  const DWORD count = connection_count < safe_count
      ? connection_count : safe_count;
  for (DWORD i = 0; i < count; ++i) {
    if (lstrcmpiW(connections[i].szDeviceType, RASDT_Vpn) == 0 &&
        connections[i].szEntryName[0] != L'\\0') {
      active.emplace_back(connections[i].szEntryName);
    }
  }
  return active;
}

bool OpenSettings() {
  const auto result = reinterpret_cast<INT_PTR>(ShellExecuteW(
      nullptr, L"open", L"ms-settings:network-vpn",
      nullptr, nullptr, SW_SHOWNORMAL));
  return result > 32;
}

}  // namespace BrowserCtrl::Vpn::WindowsProvider
