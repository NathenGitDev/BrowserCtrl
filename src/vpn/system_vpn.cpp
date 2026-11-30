#include "system_vpn.h"

#include "windows_vpn_provider.h"

namespace BrowserCtrl::Vpn {

std::vector<std::wstring> GetConfiguredVpnEntries() {
  return WindowsProvider::GetConfiguredVpnEntries();
}

std::vector<std::wstring> GetActiveConnections() {
  return WindowsProvider::GetActiveConnections();
}

bool ConnectEntry(const std::wstring& entry_name, HWND owner,
                  DWORD* error_code) {
  return WindowsProvider::ConnectEntry(entry_name, owner, error_code);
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
