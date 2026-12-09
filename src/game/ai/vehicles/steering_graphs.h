#pragma once

#include <cstddef>

namespace nfs::ai {

// The keyed-table sampler reads a flat binary32 array of (key, value) pairs.
struct SteeringGraph {
    const float* points;
    int count;
};
static_assert(sizeof(SteeringGraph) == 8);
static_assert(offsetof(SteeringGraph, count) == 4);

class SteeringGraphs final {
public:
    static void InitializeSpan();
    static void InitializeSecondary();

    // The steering kernel passes the descriptor in ECX without a getter call.
    static constexpr auto SpanAddressOperand() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return &span_;
#else
        return 0x0090d840u;
#endif
    }

private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static SteeringGraph span_;
    static SteeringGraph secondary_;
#endif
};

}  // namespace nfs::ai
