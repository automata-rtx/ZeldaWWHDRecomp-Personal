// SPDX-License-Identifier: MPL-2.0
#include <cassert>
#include "fork/hybrid_buttons.h"
int main() {
    fork::hybrid::Buttons pad;
    pad.sample(1, 123, 0, true);
    pad.sample(1, 124, 1, true);
    pad.sample(1, 125, 0, true);
    pad.sample(1, 128, 3, true);
    assert(pad.take(1, 129, 3, 1) == 3);
    assert(pad.take(1, 130, 3, 1) == 3);
    assert(pad.take(1, 145, 3, 2) == 2);
    assert(pad.take(1, 161, 3, 3) == 3);
    // Menu focus, new mode and large time gaps flush queued taps.
    pad.sample(1, 162, 0, false);
    assert(!pad.take(1, 163, 0, 4));
    for (int i=0; i<40; ++i) pad.sample(1, 165+i, i&1, true);
    for (int i=0; i<5; ++i) pad.take(1, 210+i, 1, 5+i);
    assert(pad.take(1, 216, 1, 10) == 1);
    pad.sample(1, 217, 0, true);
    assert(!pad.take(2, 218, 0, 11));
    pad.sample(2, 220, 0, true);
    pad.sample(2, 222, 1, true);
    pad.sample(2, 224, 0, true);
    assert(!pad.take(2, 400, 0, 12));
}
