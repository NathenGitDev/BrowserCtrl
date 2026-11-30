#include "password_generator.h"

#include <windows.h>
#include <bcrypt.h>

#include <array>
#include <cwchar>
#include <utility>
#include <cstddef>
#include <string>

namespace BrowserCtrl::Passwords {
namespace {

bool RandomByte(BYTE& value) {
  return BCryptGenRandom(nullptr, &value, sizeof(value),
                         BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0;
}

bool RandomIndex(size_t maximum, size_t& result) {
  if (maximum == 0 || maximum > 256) return false;
  const size_t limit = 256 - (256 % maximum);
  BYTE value = 0;
  do {
    if (!RandomByte(value)) return false;
  } while (static_cast<size_t>(value) >= limit);
  result = static_cast<size_t>(value) % maximum;
  return true;
}

}  // namespace

bool GeneratePassword(size_t length, std::wstring& password) {
  if (length < 12 || length > 128) return false;
  constexpr wchar_t kLower[] = L"abcdefghijkmnopqrstuvwxyz";
  constexpr wchar_t kUpper[] = L"ABCDEFGHJKLMNPQRSTUVWXYZ";
  constexpr wchar_t kDigits[] = L"23456789";
  constexpr wchar_t kSymbols[] = L"!#$%&()*+,-./:;<=>?@[]^_{|}~";
  constexpr wchar_t kAlphabet[] =
      L"abcdefghijkmnopqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ23456789"
      L"!#$%&()*+,-./:;<=>?@[]^_{|}~";

  std::wstring generated;
  generated.reserve(length);
  const wchar_t* required_sets[] = {kLower, kUpper, kDigits, kSymbols};
  for (const auto* set : required_sets) {
    size_t index = 0;
    const size_t set_length = std::wcslen(set);
    if (!RandomIndex(set_length, index)) return false;
    generated.push_back(set[index]);
  }

  const size_t alphabet_length = std::wcslen(kAlphabet);
  while (generated.size() < length) {
    size_t index = 0;
    if (!RandomIndex(alphabet_length, index)) return false;
    generated.push_back(kAlphabet[index]);
  }

  for (size_t i = generated.size(); i > 1; --i) {
    size_t index = 0;
    if (!RandomIndex(i, index)) return false;
    const wchar_t temporary = generated[i - 1];
    generated[i - 1] = generated[index];
    generated[index] = temporary;
  }
  password = std::move(generated);
  return true;
}

}  // namespace BrowserCtrl::Passwords
