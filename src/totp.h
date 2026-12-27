#pragma once
#include <cstdint>
#include <string>

namespace keyfish {
// Returns an RFC 6238 code. The secret is raw bytes, not base32 text.
std::string totp(const std::string &secret, std::uint64_t timestamp,
                 unsigned period = 30, unsigned digits = 6,
                 const std::string &algorithm = "SHA1");
}
