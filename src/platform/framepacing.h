#pragma once

#include <cstdint>

namespace nfs::platform {

// Rational counter deadlines: 75/144/165 Hz retain their fractional tick part.
// Late frames do not cause a backlog of catch-up presentations.
struct FrameDeadline {
    std::int64_t next = 0, frequency = 0;
    unsigned rate = 0, remainder = 0;

    void Reset(std::int64_t now, std::int64_t ticksPerSecond, unsigned fps) {
        next = now;
        frequency = ticksPerSecond;
        rate = fps;
        remainder = 0;
    }
    std::int64_t Advance(std::int64_t now) {
        const auto period = frequency / rate;
        next += period;
        remainder += static_cast<unsigned>(frequency % rate);
        if (remainder >= rate) { ++next; remainder -= rate; }
        if (now < next - frequency || now - next > period) {
            next = now;
            remainder = 0;
        }
        return next;
    }
};

// Called after presentation for every backend, including loading and movies.
void PacePresentation();
unsigned SelectedSimulationRate();

}  // namespace nfs::platform
