#include "game/world/roads/road_projection.h"
#include "game/math/legacy/rawmath.h"
#if defined(__x86_64__)
#include "game/world/roads/road_segment_queries.h"
#endif
#include <cmath>
#include <cstring>

namespace nfs::world {
namespace {
float Narrow(math::Calculation value) {
    volatile float rounded = static_cast<float>(value);
    return rounded;
}
void CopyWord(float* output, const float* source) {
    unsigned word;
    std::memcpy(&word, source, 4);
    std::memcpy(output, &word, 4);
}

template <class Real>
math::Calculation Project(const float* start, const float* end, const float* point, float* output,
                          unsigned clampWord) {
    float direction[3];
    direction[0] = Narrow(Real(end[0]) - start[0]);
    direction[1] = Narrow(Real(end[1]) - start[1]);
    direction[2] = Narrow(Real(end[2]) - start[2]);
    math::NormaliseIntoGated(direction, direction);

    float offset[3];
    const Real x = Real(point[0]) - start[0];
    offset[0] = Narrow(x);
    const Real y = Real(point[1]) - start[1];
    offset[1] = Narrow(y);
    const Real z = Real(point[2]) - start[2];
    offset[2] = Narrow(z);
    // The source FST32 rounds X/Z, but Y remains on the x87 stack.
    const float square = Narrow((Real(offset[2]) * offset[2] + y * y) + Real(offset[0]) * offset[0]);
    const float distance = Narrow(math::SquareRootRaw(square));
    math::NormaliseIntoGated(offset, offset);
    const Real dot =
        (Real(offset[0]) * direction[0] + Real(offset[2]) * direction[2]) + Real(offset[1]) * direction[1];
    const float travel = Narrow(dot * distance);

    const Real backX = Real(start[0]) - end[0];
    const Real backY = Real(start[1]) - end[1];
    const Real backZ = Real(start[2]) - end[2];
    const float spanSquare = Narrow((backZ * backZ + backY * backY) + backX * backX);
    const float span = Narrow(math::SquareRootRaw(spanSquare));
    // The original tests only the low byte of the clamp word.
    if (static_cast<unsigned char>(clampWord) != 0) {
        if (travel >= span) {
            CopyWord(output, end);
            CopyWord(output + 1, end + 1);
            CopyWord(output + 2, end + 2);
            return 1;
        }
        if (travel <= 0.0f) {
            CopyWord(output, start);
            CopyWord(output + 1, start + 1);
            CopyWord(output + 2, start + 2);
            return 0;
        }
    }
    // Native 76E078 normalizes direction a second time.
    math::NormaliseIntoGated(direction, direction);
    const Real stepX = Real(direction[0]) * travel;
    const Real stepY = Real(direction[1]) * travel;
    direction[2] = Narrow(Real(direction[2]) * travel);
    output[0] = Narrow(stepX + start[0]);
    output[1] = Narrow(stepY + start[1]);
    output[2] = Narrow(Real(direction[2]) + start[2]);
    return Real(travel) / span;
}
} // namespace
math::Calculation ProjectRoadLine(const float* start, const float* end, const float* point, float* output,
                                  unsigned clampWord) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        return Project<Real>(start, end, point, output, clampWord);
    });
}
#if defined(__x86_64__)
math::Calculation RoadSegmentQueries::ProjectLine(const float* start, const float* end, const float* point,
                                                  float* output, unsigned clampWord) {
    return ProjectRoadLine(start, end, point, output, clampWord);
}
#endif
} // namespace nfs::world

namespace nfs::world {
math::Calculation ProjectRoadSegment(const RoadRecordSource& source, const unsigned short* segment,
                                     const float* point, float* output, unsigned clampWord) {
    using Half = unsigned short __attribute__((may_alias));
    using Word = unsigned __attribute__((may_alias));
    const auto* nodes = source.nodes(source.context);
    const unsigned first = *reinterpret_cast<const volatile Half*>(segment);
    const unsigned second = *reinterpret_cast<const volatile Half*>(segment + 1);
    const auto* end = reinterpret_cast<const volatile Word*>(nodes + second * 0x20u);
    const auto* start = reinterpret_cast<const volatile Word*>(nodes + first * 0x20u);
    unsigned to[3], from[3];
    to[0] = end[0];
    const unsigned endY = end[1], endZ = end[2], startX = start[0];
    to[1] = endY;
    to[2] = endZ;
    from[0] = startX;
    const unsigned startY = start[1], startZ = start[2];
    from[1] = startY;
    from[2] = startZ;
    return ProjectRoadLine(reinterpret_cast<const float*>(from), reinterpret_cast<const float*>(to), point,
                           output, clampWord);
}
bool SelectClosestRoadPath(const RoadRecordSource& records, const RoadPathSource& path, const float* point,
                           RoadPathSelection& selection) {
    return math::WithPrecision([&]<class Real>() -> bool {
        if (path.entries(path.context) == nullptr || path.count(path.context) <= 0)
            return false;
        RoadPathSelection best{-1, -1.0f, 0.0f, {0, 0, 0}};
        int taken = 0;
        do {
            const unsigned short* entries = path.entries(path.context);
            const unsigned short identifier = entries[taken];
            const unsigned char* table = records.segments(records.context);
            const auto* record = reinterpret_cast<const unsigned short*>(table + identifier * 0x16u);
            float found[3];
            const math::Calculation where = ProjectRoadSegment(records, record, point, found, 1);
            const Real dz = Real(found[2]) - point[2];
            const Real dy = Real(found[1]) - point[1];
            const Real dx = Real(found[0]) - point[0];
            const Real reach = (dx * dx + dy * dy) + dz * dz;
            if (best.squaredDistance < 0.0f || reach < best.squaredDistance) {
                std::memcpy(best.point, found, sizeof best.point);
                best.squaredDistance = Narrow(reach);
                best.parameter = Narrow(where);
                best.index = taken;
            }
            ++taken;
        } while (taken < path.count(path.context));
        if (best.index < 0)
            return false;
        selection = best;
        return true;
    });
}
#if defined(__x86_64__)
math::Calculation RoadSegmentQueries::ProjectSegment(const RoadRecordSource& source,
                                                     const unsigned short* segment, const float* point,
                                                     float* output, unsigned clampWord) {
    return ProjectRoadSegment(source, segment, point, output, clampWord);
}
#endif
} // namespace nfs::world
