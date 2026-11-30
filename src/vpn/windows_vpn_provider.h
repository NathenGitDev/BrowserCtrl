#pragma once

#include <string>
#include <vector>

namespace BrowserCtrl::Vpn::WindowsProvider {

std::vector<std::wstring> GetActiveConnections();
bool OpenSettings();

}  // namespace BrowserCtrl::Vpn::WindowsProvider
