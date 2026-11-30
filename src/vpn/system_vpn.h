#pragma once

#include <windows.h>

#include <string>
#include <vector>

namespace BrowserCtrl::Vpn {

struct VpnProfile {
  std::wstring name;
  std::wstring phonebook_path;
};

struct VpnConnection {
  std::wstring name;
  std::wstring phonebook_path;
};

std::vector<VpnProfile> GetConfiguredVpnEntries();
std::vector<VpnConnection> GetActiveConnections();

bool ConnectEntry(const VpnProfile& profile, HWND owner,
                  DWORD* error_code);
bool DisconnectEntry(const VpnProfile& profile, DWORD* error_code);
std::wstring GetErrorText(DWORD error_code);

bool OpenWindowsVpnSettings();

}  // namespace BrowserCtrl::Vpn
