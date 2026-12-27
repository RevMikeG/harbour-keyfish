#include "../src/vault.h"
#include <cassert>
#include <iostream>
#include <stdexcept>
int main() {
    const std::string plain("sample\0data", 11), pass = "test password";
    std::string a = keyfish::sealVault(plain, pass), b = keyfish::sealVault(plain, pass);
    assert(a != b);
    assert(keyfish::openVault(a, pass) == plain);
    assert(keyfish::openVault(keyfish::sealVault("", pass), pass).empty());
    bool rejected = false;
    try { keyfish::openVault(a, "wrong password"); } catch (const std::runtime_error &) { rejected = true; }
    assert(rejected);
    for (size_t i : {size_t(8), size_t(24), size_t(36), a.size() - 1}) {
        auto damaged = a; damaged[i] ^= 1; rejected = false;
        try { keyfish::openVault(damaged, pass); } catch (const std::runtime_error &) { rejected = true; }
        assert(rejected);
    }
    rejected = false;
    try { keyfish::openVault("short", pass); } catch (const std::invalid_argument &) { rejected = true; }
    assert(rejected);
    rejected = false;
    try { keyfish::sealVault(plain, ""); } catch (const std::invalid_argument &) { rejected = true; }
    assert(rejected);
    std::cout << "Vault round-trip, password and tamper tests passed\n";
}
