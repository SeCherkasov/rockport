#pragma once

#include <optional>

namespace nfs::game {

// Owns the last consumed wall-clock sample, independently of simulation time.
class FrameClock {
public:
    void Reset();
    std::optional<int> Poll();

private:
    unsigned previousTick_ = 0;
};

}  // namespace nfs::game
