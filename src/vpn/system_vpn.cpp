#include "system_vpn.h"

#include "windows_vpn_provider.h"

namespace BrowserCtrl::Vpn {

std::vector<std::wstring> GetActiveConnections() {
  return WindowsProvider::GetActiveConnections();
}

bool OpenWindowsVpnSettings() {
  return WindowsProvider::OpenSettings();
}

}  // namespace BrowserCtrl::Vpn
