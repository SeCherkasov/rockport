#pragma once
#include "game/race/status/route_lengths.h"
#include "game/math/calculation.h"
#include <cstddef>
#include <span>
#include <vector>
namespace nfs::race {
struct RouteVector {
    float value[3];
    unsigned unused;
};
static_assert(sizeof(RouteVector) == 16);
class RouteNavigation {
  public:
    virtual void Configure(unsigned policy, unsigned char flag, unsigned mode) = 0;
    virtual void Initialize(const float* point, const float* heading) = 0;
    virtual bool Valid() const = 0;
    virtual short Segment() const = 0;
    virtual float SegmentPosition() const = 0;
    virtual unsigned char Direction() const = 0;
    virtual void Advance(float amount, const float* heading) = 0;
    virtual bool Find(const float* goal, const float* heading,
                      std::span<const unsigned char, 32> allowedShortcuts) = 0;
    virtual void MarkPath() = 0;
    virtual float RemainingDistance() = 0;
    virtual unsigned char FirstMarkedSlot() = 0;
    virtual std::span<const unsigned short> CrossedSegments() const = 0;
    virtual ~RouteNavigation() = default;
};
class RouteRoads {
  public:
    virtual unsigned short SegmentFlags(int segment) = 0;
    virtual void SetSegmentFlags(int segment, unsigned short flags) = 0;
    virtual short RoadKey(unsigned short segment) = 0;
    virtual unsigned short SegmentLength(int segment) = 0;
    virtual unsigned short RoadWeight(short road) = 0;
    virtual unsigned short RoadScale(short road) = 0;
    virtual float PathLengthScale() = 0;
    virtual void SetRoadScale(short road, unsigned short scale) = 0;
    virtual float SegmentScale() = 0;
    virtual float WeightScale() = 0;
    virtual float FixedPointScale() = 0;
    virtual ~RouteRoads() = default;
};
struct RouteDistanceState {
    int mode;
    const unsigned short* path;
    int count;
    short sourceSegment;
    float sourceProgress;
    unsigned short targetSegment;
    float targetProgress;
    const volatile short* sourceSegmentField = nullptr;
    const volatile float* sourceProgressField = nullptr;
    const volatile float* targetProgressField = nullptr;
};
math::Calculation RemainingRouteDistance(const RouteDistanceState&, RouteRoads&);
float MeasureCheckpointRoute(RouteNavigation& navigation, RouteRoads& roads, const RouteVector* positions,
                             const RouteVector* headings, unsigned from, unsigned to,
                             unsigned char& routeInvalid);
struct RouteLengthState {
    RaceLengths lengths{};
    unsigned char invalid{};
    std::vector<void*> nodes;
};
class RouteLengthServices {
  public:
    virtual void OpenBookkeeping() = 0;
    virtual bool HasParameters() = 0;
    virtual bool HasFinish() = 0;
    virtual void PublishRunning() = 0;
    virtual unsigned RoutePointCount() = 0;
    virtual void StartPosition(float*) = 0;
    virtual void StartHeading(float*) = 0;
    virtual void FinishPosition(float*) = 0;
    virtual void FinishHeading(float*) = 0;
    virtual void RoutePosition(unsigned, float*) = 0;
    virtual void RouteHeading(unsigned, float*) = 0;
    virtual bool ClosedRoute() = 0;
    virtual int LapCount() = 0;
    virtual float Measure(const RouteVector*, const RouteVector*, unsigned, unsigned,
                          unsigned char& invalid) = 0;
    virtual void MarkRoads(const RouteVector& lastPosition, const RouteVector& lastHeading) = 0;
    virtual void CollectNodes(std::vector<void*>&) = 0;
    virtual ~RouteLengthServices() = default;
};
// Geometry/attribute owners supply the description; numerical segment and road
// marking operations use fresh navigator owners over the same packed road source.
class NavigatedRouteLengthServices : public RouteLengthServices {
  public:
    explicit NavigatedRouteLengthServices(RouteRoads& roads) : roads(roads) {}
    float Measure(const RouteVector*, const RouteVector*, unsigned, unsigned, unsigned char&) final;
    void MarkRoads(const RouteVector&, const RouteVector&) final;

  protected:
    // Each segment and the final marking pass use a fresh navigator owner.
    // Its runtime lifetime/bindings are provided independently of the kernels.
    virtual RouteNavigation& BeginNavigation() = 0;

  private:
    RouteRoads& roads;
};
void DetermineRouteLength(RouteLengthState& state, RouteLengthServices& source);
void MeasureRouteLengths(RaceLengths& lengths, const RouteVector* positions, const RouteVector* headings,
                         unsigned count, RouteLengthServices& source, unsigned char& invalid);
void MarkRouteRoads(RouteNavigation& navigation, RouteRoads& roads, const float* position,
                    const float* heading);
} // namespace nfs::race
