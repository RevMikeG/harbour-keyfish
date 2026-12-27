#include "../src/totp.h"
#include <cassert>
#include <iostream>
#include <stdexcept>

int main() {
    const std::string s1 = "12345678901234567890";
    const std::string s256 = "12345678901234567890123456789012";
    const std::string s512 = "1234567890123456789012345678901234567890123456789012345678901234";
    const unsigned long long times[] = {59ULL, 1111111109ULL, 1111111111ULL, 1234567890ULL, 2000000000ULL, 20000000000ULL};
    const char *v1[] = {"94287082", "07081804", "14050471", "89005924", "69279037", "65353130"};
    const char *v256[] = {"46119246", "68084774", "67062674", "91819424", "90698825", "77737706"};
    const char *v512[] = {"90693936", "25091201", "99943326", "93441116", "38618901", "47863826"};
    for (int i = 0; i < 6; ++i) {
        assert(keyfish::totp(s1, times[i], 30, 8, "SHA1") == v1[i]);
        assert(keyfish::totp(s256, times[i], 30, 8, "SHA256") == v256[i]);
        assert(keyfish::totp(s512, times[i], 30, 8, "SHA512") == v512[i]);
    }
    assert(keyfish::totp(s1, 59) == "287082");
    bool failed = false;
    try { keyfish::totp(s1, 0, 0); } catch (const std::invalid_argument &) { failed = true; }
    assert(failed);
    failed = false;
    try { keyfish::totp(s1, 0, 30, 6, "MD5"); } catch (const std::invalid_argument &) { failed = true; }
    assert(failed);
    std::cout << "RFC 6238 vectors and invalid inputs passed\n";
}
