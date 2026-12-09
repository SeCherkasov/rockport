#pragma once

#include "game/math/precision_arithmetic.h"
#include "game/math/native_transcendentals.h"
#include <bit>
#include <cstring>

namespace nfs::render {

// CarRenderInfo's three poses, owned by a vehicle rather than its shared model.
struct VehicleFlareHistory {
    int slot = 0;
    float matrices[3][16]{};
    float positions[3][4]{};

    void Store(const float* matrix) {
        if (slot < 0) slot = 0;
        slot = std::bit_cast<int>(unsigned(slot) + 1u);
        if (slot >= 3) slot = 0;
        std::memcpy(matrices[slot], matrix, 64);
        positions[slot][1] = math::StoreCalculation32(matrix[13]);
        positions[slot][2] = math::StoreCalculation32(matrix[14]);
        std::memcpy(positions[slot], matrix + 12, 4);
    }
};

// 744E20 / RenderTrailSegment: keep every F32 publication and the unrounded
// first two products. Reserve supplies one position, Draw consumes it at once.
template<class Real, class Reserve, class Draw>
void VisitVehicleFlareTrail(const volatile int& slot, const float positions[3][4],
        const float matrices[3][16], const volatile int& steps,
        const volatile float& refreshRate, Reserve&& reserve, Draw&& draw) {
    using Wide = math::Calculation;
    const auto r = [](Wide value) { return math::RoundCalculation<Real>(value); };
    const auto f = [](Wide value) { return math::StoreCalculation32(value); };
    for (int left = 3; left > 0; --left) {
        const unsigned ahead = unsigned(left) + unsigned(slot);
        const int here = std::bit_cast<int>(ahead + 1u) % 3;
        const int next = std::bit_cast<int>(ahead + 2u) % 3;
        const float* const from = positions[here];
        const float* const to = positions[next];
        volatile float reach[3];
        for (unsigned i = 0; i < 3; ++i) reach[i] = f(r(Wide(to[i]) - from[i]));
        if (steps <= 0) continue;
        const float scalar = f(r(Wide(refreshRate) / 60));
        for (unsigned i = 0; i < 3; ++i)
            reach[i] = f(r(r(Wide(to[i]) - from[i]) * scalar));
        int step = 0;
        do {
            ++step;
            volatile float share = f(r(Wide(step) / steps));
            auto* const position = reserve();
            if (!position) continue;
            const float part = share;
            const Wide first = r(Wide(reach[0]) * part);
            const Wide second = r(Wide(reach[1]) * part);
            share = f(r(Wide(reach[2]) * part));
            position[0] = f(r(first + from[0]));
            position[1] = f(r(second + from[1]));
            position[2] = f(r(Wide(share) + from[2]));
            draw(position, matrices[here]);
        } while (step < steps);
    }
}

inline bool VehicleFlareTrailMoving(const float* motion) {
    return math::WithPrecision([&]<class Real>() {
        using Wide = math::Calculation;
        const auto r = [](Wide value) { return math::RoundCalculation<Real>(value); };
        const float x = motion[0], y = motion[1], z = motion[2];
        const Wide square = r(r(r(Wide(x) * x) + r(Wide(y) * y)) + r(Wide(z) * z));
        return r(nfs::SquareRoot(square)) > std::bit_cast<float>(0x3e4ccccdu);
    });
}

inline bool PrepareVehicleFlareTrail(VehicleFlareHistory& history,const float* matrix,
        const float* motion,bool enabled,int viewIndex,bool quiet) {
    if(quiet)return false;
    if(viewIndex==1||viewIndex==2)history.Store(matrix);
    return enabled&&VehicleFlareTrailMoving(motion);
}

}
