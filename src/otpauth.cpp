#include "otpauth.h"
#include <cstdint>
#include <limits>
#include <map>
#include <stdexcept>

namespace keyfish {
namespace {
int hex(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
std::string decode(const std::string &s) {
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '%') {
            if (i + 2 >= s.size() || hex(s[i+1]) < 0 || hex(s[i+2]) < 0)
                throw std::invalid_argument("Invalid percent encoding");
            char c = static_cast<char>(hex(s[i+1]) * 16 + hex(s[i+2]));
            if (c == '\0') throw std::invalid_argument("NUL in URI");
            out += c; i += 2;
        } else {
            if (s[i] == '\0') throw std::invalid_argument("NUL in URI");
            out += s[i];
        }
    }
    return out;
}
unsigned number(const std::string &s) {
    if (s.empty()) throw std::invalid_argument("Empty number");
    unsigned v = 0;
    for (char c : s) {
        if (c < '0' || c > '9' || v > (std::numeric_limits<unsigned>::max() - unsigned(c-'0')) / 10)
            throw std::invalid_argument("Invalid number");
        v = v * 10 + unsigned(c-'0');
    }
    return v;
}
std::string base32(const std::string &s) {
    std::string out; unsigned buffer = 0, bits = 0, symbols = 0, padding = 0;
    for (char c : s) {
        if (c == '=') { ++padding; continue; }
        if (padding) throw std::invalid_argument("Invalid Base32 padding");
        unsigned value;
        if (c >= 'A' && c <= 'Z') value = unsigned(c - 'A');
        else if (c >= 'a' && c <= 'z') value = unsigned(c - 'a');
        else if (c >= '2' && c <= '7') value = unsigned(c - '2' + 26);
        else throw std::invalid_argument("Invalid Base32 secret");
        buffer = (buffer << 5) | value; bits += 5; ++symbols;
        if (bits >= 8) { bits -= 8; out += static_cast<char>((buffer >> bits) & 0xff); }
        buffer &= (1u << bits) - 1;
    }
    unsigned rem = symbols % 8;
    if (out.empty() || (rem != 0 && rem != 2 && rem != 4 && rem != 5 && rem != 7) || buffer != 0)
        throw std::invalid_argument("Invalid Base32 length or trailing bits");
    if (padding && ((symbols + padding) % 8 != 0 || padding != (8 - rem) % 8))
        throw std::invalid_argument("Invalid Base32 padding");
    return out;
}
}
OtpEntry parseTotpUri(const std::string &uri) {
    const std::string prefix = "otpauth://totp/";
    if (uri.compare(0, prefix.size(), prefix) != 0) throw std::invalid_argument("Unsupported OTP type");
    size_t query = uri.find('?', prefix.size());
    if (query == std::string::npos || uri.find('#', query) != std::string::npos)
        throw std::invalid_argument("Invalid OTP URI");
    OtpEntry e; e.label = decode(uri.substr(prefix.size(), query-prefix.size()));
    if (e.label.empty()) throw std::invalid_argument("Missing label");
    std::map<std::string,std::string> params;
    size_t start = query + 1;
    while (start <= uri.size()) {
        size_t end = uri.find('&', start); if (end == std::string::npos) end = uri.size();
        const std::string part = uri.substr(start, end-start);
        size_t eq = part.find('=');
        if (eq == std::string::npos || eq == 0) throw std::invalid_argument("Invalid parameter");
        std::string key = decode(part.substr(0, eq));
        if (!params.emplace(key, decode(part.substr(eq+1))).second) throw std::invalid_argument("Duplicate parameter");
        if (end == uri.size()) break;
        start = end + 1;
    }
    if (!params.count("secret")) throw std::invalid_argument("Missing secret");
    e.secret = base32(params.at("secret"));
    e.issuer = params.count("issuer") ? params.at("issuer") : "";
    e.algorithm = params.count("algorithm") ? params.at("algorithm") : "SHA1";
    e.digits = params.count("digits") ? number(params.at("digits")) : 6;
    e.period = params.count("period") ? number(params.at("period")) : 30;
    if (e.algorithm != "SHA1" && e.algorithm != "SHA256" && e.algorithm != "SHA512") throw std::invalid_argument("Unsupported algorithm");
    if (e.digits < 6 || e.digits > 8 || e.period == 0) throw std::invalid_argument("Unsupported parameters");
    return e;
}
}
