#include "game/race/events/route_navigation_adapter.h"
#if defined(__x86_64__)
#include <bit>
namespace nfs::race {
namespace {
using Half = unsigned short __attribute__((may_alias, aligned(1)));
unsigned short ReadHalf(const unsigned char* base, unsigned offset) {
    return *reinterpret_cast<const volatile Half*>(base + offset);
}
void WriteHalf(const unsigned char* base, unsigned offset, unsigned short value) {
    *reinterpret_cast<volatile Half*>(const_cast<unsigned char*>(base) + offset) = value;
}
} // namespace
const unsigned char* PackedRouteRoads::Segment(int row) {
    return source.records.segments(source.records.context) + std::ptrdiff_t(row) * 22;
}
const unsigned char* PackedRouteRoads::Road(short row) {
    return source.roads(source.records.context) + std::ptrdiff_t(row) * 8;
}
unsigned short PackedRouteRoads::SegmentFlags(int row) { return ReadHalf(Segment(row), 10); }
void PackedRouteRoads::SetSegmentFlags(int row, unsigned short flags) { WriteHalf(Segment(row), 10, flags); }
short PackedRouteRoads::RoadKey(unsigned short row) {
    return std::bit_cast<short>(ReadHalf(Segment(row), 6));
}
unsigned short PackedRouteRoads::SegmentLength(int row) { return ReadHalf(Segment(row), 4); }
unsigned short PackedRouteRoads::RoadWeight(short row) { return ReadHalf(Road(row), 2); }
unsigned short PackedRouteRoads::RoadScale(short row) { return ReadHalf(Road(row), 0); }
void PackedRouteRoads::SetRoadScale(short row, unsigned short scale) { WriteHalf(Road(row), 0, scale); }
float PackedRouteRoads::SegmentScale() { return source.segmentScale(source.records.context); }
float PackedRouteRoads::WeightScale() { return source.weightScale(source.records.context); }
float PackedRouteRoads::PathLengthScale() { return source.lengthScale(source.records.context); }
float PackedRouteRoads::FixedPointScale() { return source.fixedPointScale(source.records.context); }
void PackedRouteRoads::MarkPath(world::WRoadNav& nav) {
    if (nav.navigationMode != 3)
        return;
    const int count = nav.field_2e0;
    for (int i = 0; i < count; ++i) {
        const unsigned short key = nav.pathSegments[i];
        const int segment = key;
        SetSegmentFlags(segment, SegmentFlags(segment) | 0x8000u);
        if (i >= count - 1)
            continue;
        const unsigned short firstKey = nav.pathSegments[i], secondKey = nav.pathSegments[i + 1];
        const unsigned char* first = Segment(firstKey);
        const unsigned char* second = Segment(secondKey);
        const unsigned short head = ReadHalf(first, 0);
        unsigned flags = ReadHalf(first, 10);
        if (head == ReadHalf(second, 0) || head == ReadHalf(second, 2))
            flags &= 0xfffbu;
        else
            flags |= 4;
        WriteHalf(first, 10, static_cast<unsigned short>(flags));
        const unsigned short other = ReadHalf(second, 0);
        flags = ReadHalf(second, 10);
        if (other == head || other == ReadHalf(first, 2))
            flags |= 4;
        else
            flags &= 0xfffbu;
        WriteHalf(second, 10, static_cast<unsigned short>(flags));
    }
}
unsigned char PackedRouteRoads::FirstMarkedSlot(const world::WRoadNav& nav) {
    if (nav.navigationMode == 3)
        for (int i = 0; i < nav.field_2e0; ++i) {
            const unsigned char* segment = Segment(nav.pathSegments[i]);
            if (ReadHalf(segment, 10) & 0x80u) {
                const short key = std::bit_cast<short>(ReadHalf(segment, 6));
                return *reinterpret_cast<const volatile unsigned char*>(Road(key) + 4);
            }
        }
    return 0xff;
}
void RoadNavigatorRoute::Configure(unsigned policy, unsigned char flag, unsigned mode) {
    navigator.field_54 = flag;
    navigator.navigationMode = static_cast<int>(mode);
    navigator.field_7c = std::bit_cast<int>(policy);
}
void RoadNavigatorRoute::Initialize(const float* p, const float* h) {
    world::WRoadNav::InitializeAtPoint(&navigator, p, h, 1, 1.0f);
}
bool RoadNavigatorRoute::Valid() const { return navigator.field_50 != 0; }
short RoadNavigatorRoute::Segment() const { return navigator.segmentIndex; }
float RoadNavigatorRoute::SegmentPosition() const { return navigator.segmentProgress; }
unsigned char RoadNavigatorRoute::Direction() const { return navigator.segmentEnd; }
void RoadNavigatorRoute::Advance(float amount, const float* heading) {
    navigator.Advance(std::bit_cast<unsigned>(amount), heading, 0);
}
bool RoadNavigatorRoute::Find(const float* point, const float* heading,
                              std::span<const unsigned char, 32> allowed) {
    navigator.navigationMode = 2;
    world::WRoadNav::FindPathNow(&navigator, point, heading, allowed.data());
    return navigator.navigationMode == 3;
}
void RoadNavigatorRoute::MarkPath() { roads.MarkPath(navigator); }
float RoadNavigatorRoute::RemainingDistance() {
    return static_cast<float>(RemainingRouteDistance(
        {navigator.navigationMode, navigator.pathSegments, navigator.field_2e0, navigator.segmentIndex,
         navigator.segmentProgress, navigator.field_2da, navigator.field_2dc, &navigator.segmentIndex,
         &navigator.segmentProgress, &navigator.field_2dc},
        roads));
}
unsigned char RoadNavigatorRoute::FirstMarkedSlot() { return roads.FirstMarkedSlot(navigator); }
std::span<const unsigned short> RoadNavigatorRoute::CrossedSegments() const {
    return {navigator.pathSegments, static_cast<std::size_t>(navigator.field_2e0)};
}
} // namespace nfs::race
namespace nfs::world {
math::Calculation WRoadNav::GetPathDistanceRemaining() {
    const auto& bindings = *searchBindings;
    race::PackedRouteRoads roads({bindings.source.records, bindings.source.roads,
                                  [](void*) { return 0.015259022f; }, [](void*) { return 0.061036088f; },
                                  bindings.source.lengthScale, [](void*) { return 65536.0f; }});
    return race::RemainingRouteDistance({navigationMode, pathSegments, field_2e0, segmentIndex,
                                         segmentProgress, field_2da, field_2dc, &segmentIndex,
                                         &segmentProgress, &field_2dc},
                                        roads);
}
} // namespace nfs::world
#endif
