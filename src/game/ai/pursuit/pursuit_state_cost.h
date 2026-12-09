#pragma once

namespace nfs::ai {
// 40AA00: all terms are original unsigned 32-bit publications. The caller
// retains its counter capture and supplies the accumulated 250/225 units.
constexpr unsigned ComputePursuitStateCost(unsigned destroyed, unsigned count250,
                                          unsigned count225, unsigned property) {
    return destroyed*5000u+count250*250u+count225*225u+property;
}
}
