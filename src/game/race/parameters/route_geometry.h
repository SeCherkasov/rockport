#pragma once
#include "game/race/parameters/packed_race_record.h"
namespace nfs::race {
class RouteCollection {
  public:
    virtual const void* Attribute(unsigned key, unsigned width) = 0;
    virtual ~RouteCollection() = default;
};
void ReadRouteCollectionPosition(RouteCollection& collection, float* output);
void ReadRouteCollectionHeading(RouteCollection& collection, float bias, float* output);
class RouteGeometrySource {
  public:
    virtual void Refresh() = 0;
    virtual unsigned AttributeKey(unsigned attribute, int index) = 0;
    virtual RouteCollection& Acquire(unsigned key) = 0;
    virtual void Release(RouteCollection&) = 0;
    virtual unsigned RoutePointCount() = 0;
    virtual void RoutePosition(unsigned index, float* output) = 0;
    // Capture the shared world view before either output transform.
    virtual void PrepareViewSpace() {}
    virtual void ToViewSpace(const float* point, float* result) = 0;
    virtual float PackedBoundsScale() = 0;
    virtual ~RouteGeometrySource() = default;
};
void ReadRouteGeometry(RouteGeometrySource& source, unsigned attribute, int index, bool heading, float bias,
                       float* output);
void CalculateRouteBounds(RouteGeometrySource& source, const PackedRaceRecord* packed, float* low,
                          float* high);
} // namespace nfs::race
