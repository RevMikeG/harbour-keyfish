#include "../src/protonimport.h"
#include <cassert>
#include <stdexcept>
int main() {
    const QByteArray json = R"({"version":1,"entries":[{"content":{"uri":"otpauth://totp/Example%3Atest?secret=GEZDGNBVGY3TQOJQGEZDGNBVGY3TQOJQ&issuer=Example"}},{"content":{"uri":"otpauth://hotp/test?secret=MY======"}},{"content":{}}]})";
    const auto result = keyfish::importProtonJson(json);
    assert(result.entries.size() == 1);
    assert(result.entries[0].issuer == "Example");
    assert(result.errors.size() == 2);
    const QByteArray varied = R"({"version":1,"entries":[
      {"content":{"uri":"otpauth://totp/Service%3Afirst?secret=MY======&issuer=Service&algorithm=SHA256&digits=8&period=60"}},
      {"content":{"uri":"otpauth://totp/Service%3Asecond?secret=MY======&issuer=Service&algorithm=SHA512&digits=6&period=45"}},
      {"content":{"uri":"otpauth://totp/bad?secret=MY======&algorithm=MD5"}},
      {"content":{"uri":"steam://unsupported"}},
      {"content":{"uri":"otpauth://totp/bad?secret=MY======&period=0"}}
    ]})";
    const auto parsed = keyfish::importProtonJson(varied);
    assert(parsed.entries.size() == 2);
    assert(parsed.entries[0].label == "Service:first");
    assert(parsed.entries[0].algorithm == "SHA256");
    assert(parsed.entries[0].digits == 8 && parsed.entries[0].period == 60);
    assert(parsed.entries[1].label == "Service:second");
    assert(parsed.entries[1].algorithm == "SHA512" && parsed.entries[1].period == 45);
    assert(parsed.errors.size() == 3);
    bool failed = false;
    try { keyfish::importProtonJson("{\"version\":2,\"entries\":[]}"); } catch (const std::invalid_argument &) { failed = true; }
    assert(failed);
    failed = false;
    try { keyfish::importProtonJson("not json"); } catch (const std::invalid_argument &) { failed = true; }
    assert(failed);
}
