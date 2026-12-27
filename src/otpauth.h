#pragma once
#include <string>

namespace keyfish {
struct OtpEntry {
    std::string label;
    std::string issuer;
    std::string secret; // raw bytes; never log or display
    std::string algorithm;
    unsigned digits;
    unsigned period;
};
// Parses TOTP otpauth URIs. Rejects unsupported types and malformed input.
OtpEntry parseTotpUri(const std::string &uri);
}
