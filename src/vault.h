#pragma once
#include <string>

namespace keyfish {
// Encodes a password-protected vault. Both strings may contain arbitrary bytes.
// These functions do not read or write files.
std::string sealVault(const std::string &plaintext, const std::string &password);
std::string openVault(const std::string &envelope, const std::string &password);
}
