#include "system_vpn.h"

#include "windows_vpn_provider.h"

namespace BrowserCtrl::Vpn {

std::vector<VpnProfile> GetConfiguredVpnEntries() {
  std::vector<VpnProfile> profiles;
  for (const auto& profile : WindowsProvider::GetConfiguredVpnEntries()) {
    profiles.push_back(VpnProfile{profile.name, profile.phonebook_path});
  }
  return profiles;
}

std::vector<VpnConnection> GetActiveConnections() {
  std::vector<VpnConnection> connections;
  for (const auto& connection : WindowsProvider::GetActiveConnections()) {
    connections.push_back(
        VpnConnection{connection.name, connection.phonebook_path});
  }
  return connections;
}

bool ConnectEntry(const VpnProfile& profile, HWND owner,
                  DWORD* error_code) {
  return WindowsProvider::ConnectEntry(
      WindowsProvider::VpnProfile{profile.name, profile.phonebook_path},
      owner, error_code);
}

bool DisconnectEntry(const VpnProfile& profile, DWORD* error_code) {
  return WindowsProvider::DisconnectEntry(
      WindowsProvider::VpnProfile{profile.name, profile.phonebook_path},
      error_code);
}

std::wstring GetErrorText(DWORD error_code) {
  return WindowsProvider::GetErrorText(error_code);
}

bool OpenWindowsVpnSettings() {
  return WindowsProvider::OpenSettings();
}

}  // namespace BrowserCtrl::Vpn
