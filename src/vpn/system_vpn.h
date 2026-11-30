#pragma once

#include <string>
#include <vector>

namespace BrowserCtrl::Vpn {

// Returns the names of active Windows-managed VPN connections.
// This reports OS connection state; it does not validate routing or privacy.
std::vector<std::wstring> GetActiveConnections();

// Opens the Windows VPN settings page for provider and connection setup.
bool OpenWindowsVpnSettings();

}  // namespace BrowserCtrl::Vpn
