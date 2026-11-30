#pragma once

#include <string>
#include <cstddef>

namespace BrowserCtrl::Passwords {

// Uses the Windows system-preferred cryptographic random number generator.
bool GeneratePassword(std::size_t length, std::wstring& password);

}  // namespace BrowserCtrl::Passwords
