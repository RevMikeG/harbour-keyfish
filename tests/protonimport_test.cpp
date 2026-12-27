#include "../src/protonimport.h"
#include <cassert>
#include <stdexcept>
int main() {
    const QByteArray json = R"({"version":1,"entries":[{"content":{"uri":"otpauth://totp/Example%3Atest?secret=GEZDGNBVGY3TQOJQGEZDGNBVGY3TQOJQ&issuer=Example"}},{"content":{"uri":"otpauth://hotp/test?secret=MY======"}},{"content":{}}]})";
    const auto result = keyfish::importProtonJson(json);
    assert(result.entries.size() == 1);
    assert(result.entries[0].issuer == "Example");
    assert(result.errors.size() == 2);
    bool failed = false;
    try { keyfish::importProtonJson("{\"version\":2,\"entries\":[]}"); } catch (const std::invalid_argument &) { failed = true; }
    assert(failed);
    failed = false;
    try { keyfish::importProtonJson("not json"); } catch (const std::invalid_argument &) { failed = true; }
    assert(failed);
}
