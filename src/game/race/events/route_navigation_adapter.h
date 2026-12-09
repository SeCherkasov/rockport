#pragma once
#include "game/race/events/route_runtime.h"
#include "game/world/roads/road_projection.h"
#if defined(__x86_64__)
#include "game/world/roads/wroadnav.h"
namespace nfs::race {
struct RouteRoadPublication {
    world::RoadRecordSource records;
    const unsigned char* (*roads)(void*);
    float (*segmentScale)(void*);
    float (*weightScale)(void*);
    float (*lengthScale)(void*);
    float (*fixedPointScale)(void*);
};
class PackedRouteRoads final : public RouteRoads {
  public:
    explicit PackedRouteRoads(RouteRoadPublication source) : source(source) {}
    unsigned short SegmentFlags(int) override;
    void SetSegmentFlags(int, unsigned short) override;
    short RoadKey(unsigned short) override;
    unsigned short SegmentLength(int) override;
    unsigned short RoadWeight(short) override;
    unsigned short RoadScale(short) override;
    float SegmentScale() override;
    float WeightScale() override;
    float PathLengthScale() override;
    float FixedPointScale() override;
    void SetRoadScale(short, unsigned short) override;
    void MarkPath(world::WRoadNav&);
    unsigned char FirstMarkedSlot(const world::WRoadNav&);

  private:
    RouteRoadPublication source;
    const unsigned char* Segment(int);
    const unsigned char* Road(short);
};
// The owner supplies a freshly constructed navigator for each measurement.
// This adapter preserves its typed runtime bindings and owns no legacy heap.
class RoadNavigatorRoute : public RouteNavigation {
  public:
    RoadNavigatorRoute(world::WRoadNav& navigator, PackedRouteRoads& roads)
        : navigator(navigator), roads(roads) {}
    void Configure(unsigned, unsigned char, unsigned) override;
    void Initialize(const float*, const float*) override;
    bool Valid() const override;
    short Segment() const override;
    float SegmentPosition() const override;
    unsigned char Direction() const override;
    void Advance(float, const float*) override;
    bool Find(const float*, const float*, std::span<const unsigned char, 32>) override;
    void MarkPath() override;
    float RemainingDistance() override;
    unsigned char FirstMarkedSlot() override;
    std::span<const unsigned short> CrossedSegments() const override;

  private:
    world::WRoadNav& navigator;
    PackedRouteRoads& roads;
};
} // namespace nfs::race
#endif
