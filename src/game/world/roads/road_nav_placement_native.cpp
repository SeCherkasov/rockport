#include "game/world/roads/wroadnav.h"
#include "game/world/roads/road_navigator_placement.h"
#include <bit>
#include <cstring>
namespace nfs::world {
namespace {
template <class T> T Read(const void* p, unsigned n) {
    T value;
    std::memcpy(&value, static_cast<const unsigned char*>(p) + n, sizeof value);
    return value;
}
template <class Real> float Narrow(Real value) {
    volatile float slot = value;
    return slot;
}
} // namespace
void WRoadNav::ClearCookieTrail() {
    if (cookieTrail) {
        cookieTrail->count = 0;
        cookieTrail->lastIndex = -1;
    }
    field_4 = 0;
}
void WRoadNav::UpdateCookieTrail(unsigned thresholdWord) {
    movementBindings->updateTrail(*this, thresholdWord);
}
// 777D30: the reference selects the directed end before any lateral seating.
void WRoadNav::SeatOnLink(short index, unsigned alongWord, const float* point, const float* reference,
                          unsigned char keepSeat) {
    math::WithPrecision([&]<class Real>() {
        const auto& source = movementBindings->sampling.road.records;
        void* const link =
            const_cast<unsigned char*>(source.segments(source.context)) + std::ptrdiff_t(index) * 22;
        segmentIndex = index;
        field_50 = 1;
        field_2c0 = 0;
        float direction[3];
        RoadSegmentDirection(source, link, direction);
        const Real dot = (Real(direction[2]) * Real(reference[2]) + Real(direction[1]) * Real(reference[1])) +
                         Real(direction[0]) * Real(reference[0]);
        bool reversed = dot < Real(0);
        if (field_51)
            reversed = (Read<unsigned char>(link, 0xa) & 4) == 0;
        if (reversed) {
            segmentEnd = 0;
            for (unsigned i = 0; i < 3; ++i)
                segmentDirection[i] = Narrow(Real(direction[i]) * Real(-1));
            const Real back = Real(1) - Real(std::bit_cast<float>(alongWord));
            segmentProgress = Narrow(back < Real(0) ? -back : back);
        } else {
            segmentEnd = 1;
            std::memcpy(segmentDirection, direction, 12);
            segmentProgress = std::bit_cast<float>(alongWord);
        }
        const auto* nodes = source.nodes(source.context);
        std::memcpy(segmentFarEnd, nodes + unsigned(Read<unsigned short>(link, reversed ? 2 : 0)) * 32, 12);
        std::memcpy(segmentNearEnd, nodes + unsigned(Read<unsigned short>(link, reversed ? 0 : 2)) * 32, 12);
        laneOffset = 0;
        laneTarget = 0;
        laneStart = 0;
        SetBoundPos(link, 0, 0);
        SetBoundPos(link, 0, 1);
        SetControlPos(link, 1);
        SetControlPos(link, 0);
        RebuildSplines(link);
        EvaluateSplines(link);
        if (!keepSeat)
            InitLaneOffset(point);
        ClearCookieTrail();
        UpdateCookieTrail(0x40400000u);
    });
}
int WRoadNav::InitializeAtPoint(WRoadNav* nav, const float* point, const float* heading, unsigned keepSeat,
                                float scale) {
    float along = scale;
    const int link = FindNearestRoadSegment(nav->movementBindings->sampling, nav->movementBindings->nearby,
                                            *nav, point, heading, scale, nav->position, &along);
    if (link == -1) {
        nav->segmentIndex = 0;
        nav->field_50 = 0;
        return 0;
    }
    nav->SeatOnLink(static_cast<short>(link), std::bit_cast<unsigned>(along), point, heading,
                    static_cast<unsigned char>(keepSeat));
    // Native callers use semantic placement success; i686 retains physical EAX.
    return 1;
}
void WRoadNav::InitializeAtSegment(WRoadNav* nav, unsigned segment, unsigned lane, unsigned offsetWord) {
    RoadPlacementView view{&nav->segmentIndex,    &nav->field_50,        &nav->field_2c0,
                           &nav->segmentEnd,      &nav->field_2c1,       &nav->field_2c3,
                           &nav->segmentProgress, nav->segmentDirection, nav->segmentNearEnd,
                           nav->segmentFarEnd,    &nav->laneOffset,      &nav->laneTarget,
                           &nav->laneStart};
    const auto result =
        PlaceRoadNavigatorSegment(nav->movementBindings->sampling.road, view, static_cast<short>(segment),
                                  static_cast<signed char>(lane), std::bit_cast<float>(offsetWord));
    void* link = const_cast<unsigned char*>(result.segment);
    nav->SetBoundPos(link, result.nearWord, 0);
    nav->SetBoundPos(link, result.farWord, 1);
    nav->SetControlPos(link, 1);
    nav->SetControlPos(link, 0);
    nav->RebuildSplines(link);
    nav->EvaluateSplines(link);
    nav->ClearCookieTrail();
    nav->UpdateCookieTrail(0x40400000u);
}
// 77BEB0: projection seeds a two-resolution spline walk before seating.
void WRoadNav::PlaceOnSegment(short index, const float* point, const float* heading, unsigned char keepSeat) {
    const auto& source = movementBindings->sampling;
    const auto& records = source.road.records;
    const auto* segment = records.segments(records.context) + std::ptrdiff_t(index) * 22;
    float along = Narrow(
        ProjectRoadSegment(records, reinterpret_cast<const unsigned short*>(segment), point, position, 1));
    if (Read<unsigned char>(segment, 0xb) & 1) {
        SampleRoadPoint(source, segment, along, position);
        WalkRoadSpline(source, point, position, &along, 1, unsigned(Read<short>(segment, 8)));
        WalkRoadSpline(source, point, position, &along, .25f, unsigned(Read<short>(segment, 8)));
    }
    SeatOnLink(index, std::bit_cast<unsigned>(along), point, heading, keepSeat);
}
} // namespace nfs::world
