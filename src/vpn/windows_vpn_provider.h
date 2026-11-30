#pragma once

#include <windows.h>

#include <string>
#include <vector>

namespace BrowserCtrl::Vpn::WindowsProvider {

struct VpnProfile {
  std::wstring name;
  std::wstring phonebook_path;
};

std::vector<VpnProfile> GetConfiguredVpnEntries();
std::vector<std::wstring> GetActiveConnections();

// Uses the standard Windows RAS connection dialog; Northstar never handles
// or stores VPN credentials.
bool ConnectEntry(const VpnProfile& profile, HWND owner,
                  DWORD* error_code);
bool DisconnectEntry(const std::wstring& entry_name, DWORD* error_code);
std::wstring GetErrorText(DWORD error_code);

bool OpenSettings();

}  // namespace BrowserCtrl::Vpn::WindowsProvider
