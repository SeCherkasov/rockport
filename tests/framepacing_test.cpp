#include "platform/framepacing.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

int main() {
    using nfs::platform::FrameDeadline;
    // One simulated hour catches accumulated truncation at non-divisor rates.
    for (long long frequency : {1000LL, 1000000LL, 1000000000LL}) {
        for (unsigned rate : {60u, 75u, 100u, 120u, 144u, 165u, 180u, 240u, 360u, 480u}) {
            FrameDeadline clock;
            clock.Reset(0, frequency, rate);
            for (unsigned frame = 1; frame <= rate * 3600; ++frame) {
                const auto next = clock.Advance(clock.next);
                assert(next == static_cast<long long>(frame) * frequency / rate);
            }
            assert(clock.next == frequency * 3600);
            // A slow frame or focus pause must not produce catch-up bursts.
            const auto resumed = clock.next + frequency * 10;
            assert(clock.Advance(resumed) == resumed);
            assert(clock.Advance(resumed) == resumed + frequency / rate);
            clock.Reset(resumed, frequency, 75);
            assert(clock.Advance(resumed) == resumed + frequency / 75);
        }
    }
    std::puts("PASS: 60..480 Hz, fractional deadlines over one hour, slow frames, refresh changes");
}
