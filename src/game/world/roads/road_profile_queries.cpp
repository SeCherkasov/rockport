#include "game/world/roads/road_profile_queries.h"
#include <cstdint>
#include <cstring>
namespace nfs::world {
namespace {
template <class T> T Read(const void* base, unsigned offset) {
    T value;
    std::memcpy(&value, static_cast<const unsigned char*>(base) + offset, sizeof value);
    return value;
}
} // namespace
unsigned char ResolveRoadProfiles(const RoadProfileSource& source, const void* segment,
                                  RoadLaneProfile** output) {
    const unsigned firstIndex = Read<std::uint16_t>(segment, 0),
                   secondIndex = Read<std::uint16_t>(segment, 2);
    const unsigned char* nodes = source.records.nodes(source.records.context);
    const auto address = reinterpret_cast<std::uintptr_t>(nodes);
    const auto* first = reinterpret_cast<const unsigned char*>(address + firstIndex * 0x20u);
    const auto* second = reinterpret_cast<const unsigned char*>(address + secondIndex * 0x20u);
    if (first && second) {
        const int firstProfile = Read<std::int16_t>(first, 0xe);
        if (firstProfile >= 0 && Read<std::int16_t>(second, 0xe) >= 0) {
            const auto* profiles = source.profiles(source.records.context);
            output[0] = reinterpret_cast<RoadLaneProfile*>(const_cast<unsigned char*>(profiles) +
                                                           unsigned(firstProfile) * 0x40u);
            // The first output can alias the second index or the profile source.
            const int secondProfile = Read<std::int16_t>(second, 0xe);
            profiles = source.profiles(source.records.context);
            output[1] = reinterpret_cast<RoadLaneProfile*>(const_cast<unsigned char*>(profiles) +
                                                           unsigned(secondProfile) * 0x40u);
            return 1;
        }
    }
    output[0] = source.fallback;
    output[1] = source.fallback;
    return 0;
}
math::Calculation InterpolateRoadUpper(const RoadProfileSource& source, const void* segment, int lane,
                                       float amount) {
    RoadLaneProfile* ends[2];
    ResolveRoadProfiles(source, segment, ends);
    const int first = ends[0]->PackedUpper(unsigned(lane)), second = ends[1]->PackedUpper(unsigned(lane));
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        const Real near = Real(first) * Real(source.laneScale(source.records.context));
        const Real far = Real(second) * Real(source.laneScale(source.records.context));
        return (far - near) * Real(amount) + near;
    });
}
math::Calculation RoadSegmentLength(const RoadProfileSource& source, int index) {
    const auto* segments = source.records.segments(source.records.context);
    const unsigned length = Read<std::uint16_t>(segments + std::ptrdiff_t(index) * 0x16, 4);
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        return Real(length) * Real(source.lengthScale(source.records.context));
    });
}
} // namespace nfs::world
