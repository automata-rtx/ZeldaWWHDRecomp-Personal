// FORK: simulate saved preferences without touching the user's settings.
#define WWHD_DECOMP 1
#include "../../src/fork/hybrid_direct.h"
#include <cassert>
#include <string_view>

namespace hostui {
std::string stored;
bool get(const char* key, std::string& v) {
    assert(std::string_view(key) == "fork.hybridDirectCamera");
    v = stored;
    return !stored.empty();
}
void set(const char* key, const std::string& v) {
    assert(std::string_view(key) == "fork.hybridDirectCamera");
    stored = v;
}
}
int main() {
    using namespace fork::hybrid;
    namespace cam = fork_camera;
    assert(!cam::enabled(false) && cam::enabled(true));
    request(true);
    assert(!cam::enabled(false) && cam::checked(false));
    latch();
    cam::load();
    assert(cam::enabled(false) && cam::enabled(true));
    cam::save(false);
    assert(!cam::checked(true) && !cam::enabled(true));
    disable();
    assert(cam::checked(true) && !cam::enabled(true));
    latch();
    assert(!cam::enabled(false) && cam::enabled(true));
    cam::direct = true;
    cam::load();
    request(true, 144);
    latch();
    assert(!cam::enabled(true));
    cam::save(true);
    assert(cam::enabled(false) && hostui::stored == "1");
}
