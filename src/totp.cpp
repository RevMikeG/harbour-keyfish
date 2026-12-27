#include "totp.h"
#include <openssl/evp.h>
#include <openssl/hmac.h>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace keyfish {
std::string totp(const std::string &secret, std::uint64_t timestamp,
                 unsigned period, unsigned digits, const std::string &algorithm) {
    if (secret.empty() || secret.size() > static_cast<size_t>(std::numeric_limits<int>::max()) || period == 0 || digits < 6 || digits > 8)
        throw std::invalid_argument("Invalid TOTP parameters");
    const EVP_MD *md = nullptr;
    if (algorithm == "SHA1") md = EVP_sha1();
    else if (algorithm == "SHA256") md = EVP_sha256();
    else if (algorithm == "SHA512") md = EVP_sha512();
    else throw std::invalid_argument("Unsupported TOTP algorithm");
    std::uint64_t counter = timestamp / period;
    unsigned char message[8];
    for (int i = 7; i >= 0; --i) { message[i] = counter & 0xff; counter >>= 8; }
    unsigned char digest[EVP_MAX_MD_SIZE];
    unsigned length = 0;
    if (!HMAC(md, secret.data(), static_cast<int>(secret.size()), message, sizeof(message), digest, &length))
        throw std::runtime_error("HMAC failed");
    unsigned offset = digest[length - 1] & 0x0f;
    if (offset + 4 > length) throw std::runtime_error("Invalid HMAC output");
    std::uint32_t binary = (std::uint32_t(digest[offset] & 0x7f) << 24) |
        (std::uint32_t(digest[offset + 1]) << 16) |
        (std::uint32_t(digest[offset + 2]) << 8) | digest[offset + 3];
    std::uint32_t modulus = 1;
    for (unsigned i = 0; i < digits; ++i) modulus *= 10;
    std::ostringstream out;
    out << std::setw(digits) << std::setfill('0') << binary % modulus;
    return out.str();
}
}
