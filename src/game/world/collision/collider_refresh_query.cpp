#include "game/math/native_exponent.h"
#include "game/world/collision/collider_refresh_query.h"
#include "game/world/collision/collision_computations.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/geometry/geometry_kernels.h"
#include "game/math/calculation.h"
#include <cstring>
#include <algorithm>
#include <cmath>

namespace nfs::world {
namespace {
void RawTriple(float* destination, const float* source) {
    for (unsigned i = 0; i < 3; ++i) {
        unsigned word;
        std::memcpy(&word, source + i, 4);
        std::memcpy(destination + i, &word, 4);
    }
}
bool ScaledContains(const ColliderBounds& bounds, const float* point, float margin, bool& answer) {
    const float a[4] = {bounds.probeRadius, point[0], point[1], point[2]};
    const float b[4] = {margin, bounds.probe[0], bounds.probe[1], bounds.probe[2]};
    double largest = 0;
    for (unsigned i = 0; i < 4; ++i) {
        if (!std::isfinite(a[i]) || !std::isfinite(b[i]))
            return false;
        largest = std::max(largest, std::abs(double(a[i]) - double(b[i])));
    }
    if (largest == 0 || (largest >= 0x1p-60 && largest <= 0x1p60))
        return false;
    int exponent;
    ::nfs::math::NativeFrexp(largest, &exponent);
    float delta[4];
    for (unsigned i = 0; i < 4; ++i) {
        // Equal distant origins cancel before rescaling; unequal binary32
        // operands lie within 24 exponent steps of their nonzero difference.
        if (a[i] == b[i])
            delta[i] = 0;
        else {
            const float aa = ::nfs::math::NativeLdexp(double(a[i]), -exponent), bb = ::nfs::math::NativeLdexp(double(b[i]), -exponent);
            delta[i] = aa - bb;
        }
    }
    answer = delta[0] >= 0 &&
             delta[0] * delta[0] > ((delta[1] * delta[1] + delta[2] * delta[2]) + delta[3] * delta[3]);
    return true;
}

unsigned Compose(unsigned wanted, bool contained) {
    return (wanted & 0x10u) | (contained ? 0u : wanted & 0xcu);
}
} // namespace
bool ColliderContainsSphere(const ColliderBounds& bounds, const float* position, float radius) {
    return math::WithPrecision([&]<class Real>() {
        if constexpr (sizeof(Real) == sizeof(float)) {
            bool answer;
            if (ScaledContains(bounds, position, radius, answer))
                return answer;
        }
        const Real reach = Real(bounds.probeRadius) - radius;
        if (reach < 0)
            return false;
        const Real z = Real(position[2]) - bounds.probe[2], y = Real(position[1]) - bounds.probe[1],
                   x = Real(position[0]) - bounds.probe[0];
        return reach * reach > ((x * x + y * y) + z * z);
    });
}
void RefreshColliderQuery(ColliderRefreshContext& context, const float* position, float radius, bool full) {
    if (!context.lists.WorldHasCollision()) {
        context.lists.ClearDormantLists();
        return;
    }
    const unsigned wanted = context.wanted;
    const unsigned mask =
        Compose(wanted, context.armed != 0 && ColliderContainsSphere(context.bounds, position, radius));
    if (mask != 0) {
        context.lists.ClearSelectedLists(static_cast<unsigned char>(mask));
        context.lists.RefreshPrimaryLists(mask);
        if (mask == context.wanted) {
            RawTriple(context.bounds.position, position);
            context.bounds.radius = radius;
            if (full)
                SweepColliderBounds(context.bounds.position, context.bounds.probe, context.bounds.last,
                                    context.bounds.start, context.armed != 0, radius,
                                    &context.bounds.probeRadius);
            else {
                const float expanded = math::WithPrecision([&]<class Real>() {
                    volatile float value = Real(radius) * 0x1.19999ap0f;
                    return value;
                });
                unsigned first, second, third;
                std::memcpy(&first, context.bounds.position, 4);
                std::memcpy(context.bounds.probe, &first, 4);
                std::memcpy(&second, context.bounds.position + 1, 4);
                context.bounds.probeRadius = expanded;
                std::memcpy(&third, context.bounds.position + 2, 4);
                std::memcpy(context.bounds.probe + 1, &second, 4);
                std::memcpy(context.bounds.probe + 2, &third, 4);
            }
        }
        context.lists.RefreshSecondaryLists(mask);
    }
    if (full) {
        RawTriple(context.bounds.last, position);
        RawTriple(context.bounds.start, position);
        context.bounds.startRadius = radius;
    }
}
unsigned SelectColliderPointFlags(const ColliderBounds& bounds, bool armed, unsigned wanted,
                                  const float* point, float margin) {
    return Compose(wanted, armed && ColliderContainsSphere(bounds, point, margin));
}
unsigned SelectColliderSegmentFlags(const ColliderBounds& bounds, bool armed, unsigned wanted,
                                    const float* segment) {
    return Compose(wanted, armed && math::SegmentInsideSphere(&bounds, segment));
}
void RefreshColliderSegment(ColliderRefreshContext& context, const float* segment) {
    if (!context.lists.WorldHasCollision()) {
        context.lists.ClearDormantLists();
        return;
    }
    const unsigned mask =
        SelectColliderSegmentFlags(context.bounds, context.armed != 0, context.wanted, segment);
    if (mask != 0) {
        context.lists.ClearSelectedLists(static_cast<unsigned char>(mask));
        context.lists.RefreshPrimaryLists(mask);
        if (mask == context.wanted) {
            math::WithPrecision([&]<class Real>() {
                for (unsigned i = 0; i < 3; ++i) {
                    volatile float value = Real(segment[4 + i]) + segment[i];
                    context.bounds.position[i] = value;
                }
                for (auto& coordinate : context.bounds.position) {
                    volatile float value = Real(coordinate) * 0.5f;
                    coordinate = value;
                }
                const Real radius =
                    Real(math::geometry::Distance3DRaw(context.bounds.position, segment, true));
                context.bounds.radius = radius;
                context.bounds.startRadius = radius;
                const Real expanded = radius * 0x1.19999ap0f;
                RawTriple(context.bounds.start, context.bounds.position);
                RawTriple(context.bounds.probe, context.bounds.position);
                context.bounds.probeRadius = expanded;
            });
        }
        context.lists.RefreshSecondaryLists(mask);
    }
    RawTriple(context.bounds.last, segment);
}
} // namespace nfs::world
