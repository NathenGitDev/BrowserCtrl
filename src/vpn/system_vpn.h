#pragma once

#include <windows.h>

#include <string>
#include <vector>

namespace BrowserCtrl::Vpn {

struct VpnProfile {
  std::wstring name;
  std::wstring phonebook_path;
};

std::vector<VpnProfile> GetConfiguredVpnEntries();
std::vector<std::wstring> GetActiveConnections();

bool ConnectEntry(const VpnProfile& profile, HWND owner,
                  DWORD* error_code);
bool DisconnectEntry(const std::wstring& entry_name, DWORD* error_code);
std::wstring GetErrorText(DWORD error_code);

bool OpenWindowsVpnSettings();

}  // namespace BrowserCtrl::Vpn
