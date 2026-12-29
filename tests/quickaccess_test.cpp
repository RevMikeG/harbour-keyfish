#include "../src/quickaccess.h"
#include <cassert>
#include <iostream>
int main() {
    std::uint64_t now = 100;
    QuickAccess gate([&now](){ return now; });
    const std::vector<unsigned char> key = {'t','e','s','t'};
    std::vector<unsigned char> out;
    assert(gate.enroll("123456", key));
    assert(gate.unlock("123456", out) && out == key);
    now += 60;
    assert(gate.unlock("123456", out));
    now = 100 + 8 * 60 * 60;
    assert(!gate.unlock("123456", out) && out.empty() && !gate.enabled());
    assert(gate.configured() && gate.reactivate(key));
    assert(gate.unlock("123456", out) && out == key);
    assert(gate.enroll("123456", key));
    for (int i = 0; i < 5; ++i) assert(!gate.unlock("000000", out));
    assert(!gate.enabled() && !gate.unlock("123456", out));
    assert(gate.enroll("123456", key));
    assert(!gate.enroll("12345", key));
    assert(gate.unlock("123456", out));
    gate.clear(); assert(!gate.enabled());
    std::cout << "Quick access expiry and failure tests passed\n";
}
