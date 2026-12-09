#include "game/race/parameters/route_geometry.h"
#include "game/race/events/route_math.h"
#include <cstring>
#include "game/math/transforms/transform.h"
namespace nfs::math {
void TurnRowsAboutSecondAxis(const void* source, float turns, void* result);
}
namespace nfs::race {
void ReadRouteCollectionPosition(RouteCollection& collection, float* output) {
    RemapRoutePosition(collection.Attribute(0x9f743a0eu, 12), output);
}
void ReadRouteCollectionHeading(RouteCollection& collection, float bias, float* output) {
    const float rotation = *static_cast<const float*>(collection.Attribute(0x5a6a57c6u, 4));
    const float turns = RouteHeadingTurns(bias, rotation, -0x1.6c16c2p-9f);
    float matrix[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    float vector[3] = {0, 0, 1};
    math::TurnRowsAboutSecondAxis(matrix, turns, matrix);
    reinterpret_cast<const math::Matrix4*>(matrix)->Rotate(vector, vector);
    std::memcpy(output, vector, 12);
}
void ReadRouteGeometry(RouteGeometrySource& source, unsigned attribute, int index, bool heading, float bias,
                       float* output) {
    source.Refresh();
    float words[3]{};
    const unsigned key = source.AttributeKey(attribute, index);
    if (key) {
        RouteCollection& collection = source.Acquire(key);
        struct Release {
            RouteGeometrySource& source;
            RouteCollection& collection;
            ~Release() { source.Release(collection); }
        } release{source, collection};
        if (heading)
            ReadRouteCollectionHeading(collection, bias, words);
        else
            ReadRouteCollectionPosition(collection, words);
    }
    std::memcpy(output, words, 12);
}
void CalculateRouteBounds(RouteGeometrySource& source, const PackedRaceRecord* packed, float* low,
                          float* high) {
    if (packed) {
        const float scale = source.PackedBoundsScale();
        low[0] = RouteSpan(packed->boundsLowFirst, scale);
        low[1] = RouteSpan(packed->boundsLowSecond, scale);
        high[0] = RouteSpan(packed->boundsHighFirst, scale);
        high[1] = RouteSpan(packed->boundsHighSecond, scale);
        return;
    }
    source.Refresh();
    float point[3];
    ReadRouteGeometry(source, 0xe43b2cccu, 0, false, 0, point);
    float lowPair[2] = {point[2], -point[0]};
    float highPair[2] = {point[2], -point[0]};
    auto include = [&] {
        if (point[2] < lowPair[0])
            lowPair[0] = point[2];
        if (highPair[0] < point[2])
            highPair[0] = point[2];
        const float away = -point[0];
        if (away < lowPair[1])
            lowPair[1] = away;
        if (highPair[1] < away)
            highPair[1] = away;
    };
    source.Refresh();
    if (source.AttributeKey(0xb0a24adcu, 0)) {
        ReadRouteGeometry(source, 0xb0a24adcu, 0, false, 0, point);
        include();
    }
    for (unsigned i = 0;; ++i) {
        source.Refresh();
        if (i >= source.RoutePointCount())
            break;
        source.RoutePosition(i, point);
        include();
    }
    source.PrepareViewSpace();
    float lowOut[2], highOut[2];
    source.ToViewSpace(lowPair, lowOut);
    source.ToViewSpace(highPair, highOut);
    low[0] = lowOut[0];
    low[1] = lowOut[1];
    high[0] = highOut[0];
    high[1] = highOut[1];
}
} // namespace nfs::race
