#if defined(__x86_64__)
#include "game/world/roads/wroadnav.h"
#include "game/world/roads/road_navigation_bindings.h"
#include "game/math/calculation.h"
#include <bit>

namespace nfs::world {
// 765FD0: the record flag and current end decide whether reversal is legal.
bool WRoadNav::IsWrongWay() const {
    if (field_51 == 0u)
        return false;
    const auto& source = movementBindings->sampling.road.records;
    if (!movementBindings->shortcutEnabled(source.context))
        return false;
    if (field_50 == 0u)
        return false;
    const unsigned char* const record = source.segments(source.context) + segmentIndex * 22;
    unsigned short flags;
    __builtin_memcpy(&flags, record + 0xa, sizeof(flags));
    if ((flags >> 15) == 0u)
        return false;
    return ((flags >> 2) & 1u) != (segmentEnd == 1u ? 1u : 0u);
}

// 77BAC0: reverse the standing segment, then rebuild its geometry and trail.
void WRoadNav::Reverse() {
    const auto& source = movementBindings->sampling.road.records;
    if (field_51 != 0u && movementBindings->shortcutEnabled(source.context) && !IsWrongWay()) {
        if (field_7c == 2 || field_7c == 4)
            return;
    }
    segmentProgress =
        math::WithPrecision([&]<class Real> { return static_cast<float>(Real(1.0f) - segmentProgress); });
    segmentEnd ^= 1u;
    void* const record = const_cast<unsigned char*>(source.segments(source.context)) + segmentIndex * 22;
    const unsigned offset = std::bit_cast<unsigned>(laneOffset);
    SetBoundPos(record, offset, 0);
    SetBoundPos(record, offset, 1);
    SetControlPos(record, 1);
    SetControlPos(record, 0);
    RebuildSplines(record);
    EvaluateSplines(record);
    ClearCookieTrail();
    UpdateCookieTrail(0x40400000u);
}
} // namespace nfs::world
#endif
