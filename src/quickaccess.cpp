#include "quickaccess.h"
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <limits>
#include <utility>

namespace {
const std::uint64_t window = 8 * 60 * 60;
const int iterations = 200000;
bool valid(const std::string &pin) {
    if (pin.size() != 6) return false;
    for (char c : pin) if (c < '0' || c > '9') return false;
    return true;
}
bool derive(const std::string &pin, const unsigned char *salt, unsigned char *result) {
    return PKCS5_PBKDF2_HMAC(pin.data(), int(pin.size()), salt, 16, iterations,
                             EVP_sha256(), 32, result) == 1;
}
}
QuickAccess::QuickAccess(Clock clock) : clock_(std::move(clock)) {}
QuickAccess::~QuickAccess() { clear(); }
void QuickAccess::clearCredential() {
    if (!credential_.empty()) OPENSSL_cleanse(credential_.data(), credential_.size());
    credential_.clear();
    deadline_ = 0;
}
void QuickAccess::clear() {
    clearCredential();
    configured_ = false;
    OPENSSL_cleanse(salt_.data(), salt_.size());
    OPENSSL_cleanse(verifier_.data(), verifier_.size());
    deadline_ = 0; failures_ = 0;
}
bool QuickAccess::enabled() {
    if (!deadline_) return false;
    if (clock_() >= deadline_) { clearCredential(); return false; }
    return true;
}
bool QuickAccess::enroll(const std::string &pin, const std::vector<unsigned char> &credential) {
    if (!valid(pin) || credential.empty()) return false;
    const auto now = clock_();
    if (now > std::numeric_limits<std::uint64_t>::max() - window) return false;
    std::array<unsigned char,16> salt;
    std::array<unsigned char,32> verifier;
    if (RAND_bytes(salt.data(), int(salt.size())) != 1 || !derive(pin, salt.data(), verifier.data())) return false;
    clear(); salt_ = salt; verifier_ = verifier; credential_ = credential; deadline_ = now + window; configured_ = true;
    OPENSSL_cleanse(verifier.data(), verifier.size());
    return true;
}
bool QuickAccess::unlock(const std::string &pin, std::vector<unsigned char> &credential) {
    if (!credential.empty()) OPENSSL_cleanse(credential.data(), credential.size());
    credential.clear();
    if (!enabled()) return false;
    std::array<unsigned char,32> candidate = {};
    const bool ok = valid(pin) && derive(pin, salt_.data(), candidate.data()) &&
                    CRYPTO_memcmp(candidate.data(), verifier_.data(), candidate.size()) == 0;
    OPENSSL_cleanse(candidate.data(), candidate.size());
    if (!ok) { if (++failures_ >= 5) clear(); return false; }
    failures_ = 0; credential = credential_; return true;
}

bool QuickAccess::reactivate(const std::vector<unsigned char> &credential) {
    if (!configured_ || credential.empty()) return false;
    const auto now = clock_();
    if (now > std::numeric_limits<std::uint64_t>::max() - window) return false;
    clearCredential();
    credential_ = credential;
    deadline_ = now + window;
    failures_ = 0;
    return true;
}
