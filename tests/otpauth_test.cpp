#include "../src/otpauth.h"
#include "../src/totp.h"
#include <cassert>
#include <iostream>
#include <stdexcept>
#include <vector>
int main() {
    auto e = keyfish::parseTotpUri("otpauth://totp/Example%3Amike%40example.org?secret=GEZDGNBVGY3TQOJQGEZDGNBVGY3TQOJQ&issuer=Example&digits=8");
    assert(e.label == "Example:mike@example.org" && e.issuer == "Example");
    assert(e.secret == "12345678901234567890" && e.period == 30);
    assert(keyfish::totp(e.secret, 59, e.period, e.digits, e.algorithm) == "94287082");
    assert(keyfish::parseTotpUri("otpauth://totp/a?secret=MY======").secret == "f");
    const std::vector<std::string> invalid = {
        "otpauth://hotp/a?secret=MY======", "otpauth://totp/a?secret=MZ======",
        "otpauth://totp/a?secret=M", "otpauth://totp/a?secret=MY===",
        "otpauth://totp/a?secret=MY======&secret=MY======",
        "otpauth://totp/a?secret=MY======&period=0",
        "otpauth://totp/a?secret=MY======&digits=999999999999999999",
        "otpauth://totp/a?secret=MY======&algorithm=MD5",
        "otpauth://totp/%XX?secret=MY======"};
    for (const auto &uri : invalid) {
        bool failed = false;
        try { keyfish::parseTotpUri(uri); } catch (const std::invalid_argument &) { failed = true; }
        assert(failed);
    }
    std::cout << "OTP URI tests passed\n";
}
