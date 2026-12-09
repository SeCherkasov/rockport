#include "game/world/roads/road_navigator_placement.h"
#include "game/math/vectors/vector_normalization.h"
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
namespace nfs::world {
namespace {
template <class T> T Read(const void* base, std::ptrdiff_t offset) {
    T value;
    std::memcpy(&value, static_cast<const unsigned char*>(base) + offset, sizeof value);
    return value;
}
template <class Real> float Narrow(Real value) {
    volatile float rounded = value;
    return rounded;
}
void CopyPosition(const unsigned char* from, float* to) {
    for (unsigned axis = 0; axis < 3; ++axis)
        std::memcpy(to + axis, from + axis * 4, 4);
}
} // namespace
void RoadSegmentDirection(const RoadRecordSource& source, const void* segment, float* output) {
    const unsigned first = Read<std::uint16_t>(segment, 0), second = Read<std::uint16_t>(segment, 2);
    const auto* nodes = source.nodes(source.context);
    const auto* start = reinterpret_cast<const float*>(nodes + first * 0x20u);
    const auto* end = reinterpret_cast<const float*>(nodes + second * 0x20u);
    float delta[3];
    math::WithPrecision([&]<class Real>() {
        const Real x = Real(end[0]) - Real(start[0]), y = Real(end[1]) - Real(start[1]),
                   z = Real(end[2]) - Real(start[2]);
        delta[2] = Narrow(z);
        delta[0] = Narrow(x);
        delta[1] = Narrow(y);
    });
    math::NormaliseIntoGated(delta, output);
}
RoadPlacementWidths PlaceRoadNavigatorSegment(const RoadProfileSource& source, RoadPlacementView out,
                                              short index, signed char lane, float progress) {
    *out.segmentIndex = index;
    *out.initialized = 1;
    *out.placementFlag = 0;
    const auto* segment = source.records.segments(source.records.context) + std::ptrdiff_t(index) * 0x16;
    float direction[3];
    RoadSegmentDirection(source.records, segment, direction);
    RoadLaneProfile* ends[2];
    ResolveRoadProfiles(source, segment, ends);
    if (lane < ends[0]->middle && !(Read<unsigned char>(segment, 0xa) & 0x40)) {
        *out.segmentEnd = 0;
        math::WithPrecision([&]<class Real>() {
            out.direction[0] = Narrow(-Real(direction[0]));
            out.direction[1] = Narrow(-Real(direction[1]));
            out.direction[2] = Narrow(-Real(direction[2]));
            *out.progress = Narrow(std::abs(Real(1) - Real(progress)));
        });
    } else {
        std::memcpy(out.direction, direction, sizeof direction);
        *out.segmentEnd = 1;
        std::memcpy(out.progress, &progress, 4);
    }
    const int facing = static_cast<signed char>(*out.segmentEnd);
    const unsigned opposed = facing == 0 ? 1u : 0u;
    const auto* nodes = source.records.nodes(source.records.context);
    const unsigned farIndex = Read<std::uint16_t>(segment, opposed * 2);
    CopyPosition(nodes + farIndex * 0x20u, out.farEnd);
    const unsigned nearIndex = Read<std::uint16_t>(segment, unsigned(facing) * 2);
    nodes = source.records.nodes(source.records.context);
    CopyPosition(nodes + nearIndex * 0x20u, out.nearEnd);
    *out.requestedLane = lane;
    *out.lane = lane;
    *out.laneOffset = 0;
    *out.laneTarget = 0;
    *out.laneStart = 0;
    const unsigned firstIndex = Read<std::uint16_t>(segment, 0);
    nodes = source.records.nodes(source.records.context);
    const auto* first = nodes + firstIndex * 0x20u;
    const auto* second = nodes + Read<std::uint16_t>(segment, 2) * 0x20u;
    const auto* far = opposed == 0 ? first : second;
    const auto* near = facing == 0 ? first : second;
    const int farProfile = Read<std::int16_t>(far, 0xe);
    const auto* profiles = source.profiles(source.records.context);
    const int nearProfile = Read<std::int16_t>(near, 0xe);
    const auto offset = std::ptrdiff_t(lane) * 4 + 4;
    const int farInteger =
        std::bit_cast<int>(Read<unsigned>(profiles + std::ptrdiff_t(farProfile) * 0x40, offset)) >> 18;
    const int nearInteger =
        std::bit_cast<int>(Read<unsigned>(profiles + std::ptrdiff_t(nearProfile) * 0x40, offset)) >> 18;
    return math::WithPrecision([&]<class Real>() {
        const float farWidth = Narrow(Real(farInteger) * Real(source.laneScale(source.records.context)));
        const Real nearWidth = Real(nearInteger) * Real(source.laneScale(source.records.context));
        const float nearRounded = Narrow(nearWidth);
        const Real blend = (nearWidth - Real(farWidth)) * Real(*out.progress) + Real(farWidth);
        *out.laneOffset = Narrow(blend);
        *out.laneTarget = Narrow(blend);
        *out.laneStart = Narrow(blend);
        return RoadPlacementWidths{segment, std::bit_cast<unsigned>(nearRounded),
                                   std::bit_cast<unsigned>(farWidth)};
    });
}
} // namespace nfs::world
