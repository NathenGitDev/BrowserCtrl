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

std::vector<std::wstring> GetActiveConnections() {
  return WindowsProvider::GetActiveConnections();
}

bool ConnectEntry(const VpnProfile& profile, HWND owner,
                  DWORD* error_code) {
  return WindowsProvider::ConnectEntry(
      WindowsProvider::VpnProfile{profile.name, profile.phonebook_path},
      owner, error_code);
}

bool DisconnectEntry(const std::wstring& entry_name, DWORD* error_code) {
  return WindowsProvider::DisconnectEntry(entry_name, error_code);
}

std::wstring GetErrorText(DWORD error_code) {
  return WindowsProvider::GetErrorText(error_code);
}

bool OpenWindowsVpnSettings() {
  return WindowsProvider::OpenSettings();
}

}  // namespace BrowserCtrl::Vpn
