#pragma once
#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

// Experimental memory-only state. The caller must verify the main credential
// before enrollment and schedule clear() at expiry. No IPC or UI is provided.
class QuickAccess {
public:
    using Clock = std::function<std::uint64_t()>;
    explicit QuickAccess(Clock clock);
    ~QuickAccess();
    QuickAccess(const QuickAccess &) = delete;
    QuickAccess &operator=(const QuickAccess &) = delete;
    bool enroll(const std::string &pin, const std::vector<unsigned char> &verifiedCredential);
    bool unlock(const std::string &pin, std::vector<unsigned char> &credential);
    bool enabled();
    bool configured() const { return configured_; }
    bool reactivate(const std::vector<unsigned char> &verifiedCredential);
    void clear();
private:
    void clearCredential();
    Clock clock_;
    bool configured_ = false;
    std::uint64_t deadline_ = 0;
    unsigned failures_ = 0;
    std::array<unsigned char,16> salt_ = {};
    std::array<unsigned char,32> verifier_ = {};
    std::vector<unsigned char> credential_;
};
