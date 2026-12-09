#include "game/world/roads/road_nearest_segment.h"
#include "game/world/roads/wroadnav.h"
#include "game/world/spatial/grid_traversal.h"
#include "game/math/legacy/rawmath.h"
#include <algorithm>
#include <cstdint>
#include <cstring>
namespace nfs::math {
Calculation UMath_Normalize(float*);
}
namespace nfs::world {
namespace {
template <class T> T Read(const void* p, std::ptrdiff_t offset) {
    T value;
    std::memcpy(&value, static_cast<const unsigned char*>(p) + offset, sizeof value);
    return value;
}
template <class Real> float Narrow(Real value) {
    volatile float slot = value;
    return slot;
}
int High(const void* profile, int index) { return Read<int>(profile, 4 + index * 4) >> 18; }
int Low(const void* profile, int index) { return int(Read<unsigned>(profile, 4 + index * 4) << 14) >> 18; }
} // namespace
// 785A00: ascending signed halfword keys; ties keep the first selected road.
int FindNearestRoadSegment(const RoadSamplingSource& sampling, const RoadNearbySource& nearby,
                           const WRoadNav& nav, const float* position, const float* heading, float weight,
                           float* pointOut, float* alongOut) {
    return math::WithPrecision([&]<class Real>() {
        const auto& source = sampling.road;
        void* const context = source.records.context;
        const void* const network = nearby.grid(context);
        bool found = false;
        float bestScore = 20000;
        short bestIndex = -1;
        float box[8]{};
        box[0] = Narrow(Real(position[0]) - Real(32));
        box[2] = Narrow(Real(position[2]) - Real(32));
        box[4] = Narrow(Real(position[0]) + Real(32));
        box[6] = Narrow(Real(position[2]) + Real(32));
        GridCellList cells;
        CollectGridBox(nearby.grid(context), box, cells);
        float direction[3];
        std::memcpy(direction, heading, 12);
        math::UMath_Normalize(direction);
        std::vector<short> keys;
        for (int cell : cells) {
            const auto* record = nearby.cell(context, network, unsigned(cell));
            if (!record)
                continue;
            const unsigned count = Read<unsigned char>(record, 0xb),
                           offset = Read<unsigned short>(record, 0x12);
            for (unsigned i = 0; i < count; ++i)
                keys.push_back(Read<short>(record, 0x14 + offset + i * 4));
        }
        std::sort(keys.begin(), keys.end());
        keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
        for (short index : keys) {
            if (int(index) >= nearby.segmentCount(context))
                continue;
            const auto* segment = source.records.segments(context) + std::ptrdiff_t(index) * 22;
            if (nav.field_54 && (Read<unsigned char>(segment, 0xa) & 1))
                continue;
            if (nav.field_51 && !(Read<unsigned short>(segment, 0xa) & 0x8000))
                continue;
            if (nav.field_52 && (Read<unsigned char>(segment, 0xa) & 2))
                continue;
            if (nav.field_53) {
                const unsigned flags = Read<unsigned char>(segment, 0xa);
                if (((flags >> 5) ^ (flags >> 1)) & 1)
                    continue;
            }
            const auto* nodes = source.records.nodes(context);
            float start[3], end[3], point[3];
            std::memcpy(start, nodes + unsigned(Read<unsigned short>(segment, 0)) * 32, 12);
            std::memcpy(end, nodes + unsigned(Read<unsigned short>(segment, 2)) * 32, 12);
            float along = Narrow(ProjectRoadLine(start, end, position, point, 1));
            Real score;
            if (Read<unsigned char>(segment, 0xb) & 1) {
                SampleRoadPoint(sampling, segment, along, point);
                WalkRoadSpline(sampling, position, point, &along, 1, unsigned(Read<short>(segment, 8)));
                score = Real(WalkRoadSpline(sampling, position, point, &along, .25f,
                                            unsigned(Read<short>(segment, 8))));
            } else {
                const Real x = Real(position[0]) - Real(point[0]), y = Real(position[1]) - Real(point[1]),
                           z = Real(position[2]) - Real(point[2]);
                score = Real(math::SquareRootRaw(Narrow((x * x + z * z) + y * y)));
            }
            if (Real(weight) > Real(0)) {
                float run[3];
                SampleRoadPointAndTangent(sampling, segment, along, point, run);
                const float turned = Narrow(-Real(run[0]));
                float normal[3] = {run[2], 0, turned};
                math::UMath_Normalize(normal);
                const float offsetX = Narrow(Real(position[0]) - Real(point[0])),
                            offsetY = Narrow(Real(position[1]) - Real(point[1])),
                            offsetZ = Narrow(Real(position[2]) - Real(point[2]));
                const Real reach = (Real(offsetX) * Real(normal[0]) + Real(normal[2]) * Real(offsetZ)) +
                                   Real(normal[1]) * Real(offsetY);
                const float reachRounded = Narrow(reach);
                const unsigned laneFlags = Read<unsigned short>(segment, 0xa);
                float inner[2], outer[2];
                for (unsigned side = 0; side < 2; ++side) {
                    const bool reversed = ((side == 0 ? laneFlags >> 10 : laneFlags >> 9) & 1) != 0;
                    const auto* node = source.records.nodes(context) +
                                       unsigned(Read<unsigned short>(segment, side * 2)) * 32;
                    const short which = Read<short>(node, 14);
                    const auto* profile = which < 0 ? reinterpret_cast<const unsigned char*>(source.fallback)
                                                    : source.profiles(context) + std::ptrdiff_t(which) * 64;
                    const int lanes = Read<unsigned char>(profile, 0),
                              split = Read<unsigned char>(profile, 1);
                    const int nearIndex = reversed ? lanes - 1 : 0,
                              nearSide = reversed ? lanes - split : split;
                    Real nearEdge = Real(High(profile, nearIndex)) * Real(source.laneScale(context));
                    if (nearSide > 0)
                        nearEdge = -nearEdge;
                    inner[side] =
                        Narrow(nearEdge -
                               (Real(Low(profile, nearIndex)) * Real(source.laneScale(context))) * Real(.5f));
                    const int last = lanes - 1, farIndex = reversed ? 0 : last,
                              farSide = reversed ? lanes - split : split;
                    Real farEdge = Real(High(profile, farIndex)) * Real(source.laneScale(context));
                    if (last < farSide)
                        farEdge = -farEdge;
                    outer[side] =
                        Narrow(farEdge +
                               (Real(Low(profile, farIndex)) * Real(source.laneScale(context))) * Real(.5f));
                }
                const float upper = Narrow((Real(outer[1]) - Real(outer[0])) * Real(along) + Real(outer[0])),
                            lower = Narrow((Real(inner[1]) - Real(inner[0])) * Real(along) + Real(inner[0]));
                Real excess;
                if (Real(reachRounded) > Real(upper))
                    excess = Real(reachRounded) - Real(upper);
                else if (Real(reachRounded) < Real(lower))
                    excess = Real(reachRounded) - Real(lower);
                else
                    excess = 0;
                const Real shift = excess - reach;
                const Real bandX = Real(normal[0]) * shift + Real(offsetX),
                           bandY = Real(normal[1]) * shift + Real(offsetY),
                           bandZ = Real(normal[2]) * shift + Real(offsetZ);
                const float bandDistance =
                    Narrow(math::SquareRootRaw(Narrow((bandX * bandX + bandZ * bandZ) + bandY * bandY)));
                const auto* ends = source.records.nodes(context);
                float from[3], to[3];
                std::memcpy(from, ends + unsigned(Read<unsigned short>(segment, 0)) * 32, 12);
                std::memcpy(to, ends + unsigned(Read<unsigned short>(segment, 2)) * 32, 12);
                float edgeX = Narrow(Real(to[0]) - Real(from[0])),
                      edgeY = Narrow(Real(to[1]) - Real(from[1]));
                const Real edgeZWide = Real(to[2]) - Real(from[2]);
                const float edgeZ = Narrow(edgeZWide);
                const Real length = Real(math::SquareRootRaw(Narrow(
                    (edgeZWide * Real(edgeZ) + Real(edgeY) * Real(edgeY)) + Real(edgeX) * Real(edgeX))));
                Real runZ;
                if (length == Real(0))
                    runZ = Real(edgeZ);
                else {
                    const Real inverse = Real(1) / length;
                    edgeX = Narrow(Real(edgeX) * inverse);
                    edgeY = Narrow(Real(edgeY) * inverse);
                    runZ = inverse * Real(edgeZ);
                }
                Real facing = (runZ * Real(direction[2]) + Real(direction[1]) * Real(edgeY)) +
                              Real(direction[0]) * Real(edgeX);
                if (!(Read<unsigned char>(segment, 0xa) & 0x40) && facing < Real(0))
                    facing = -facing;
                score = (((Real(1) - facing) * Real(10)) * Real(weight)) + Real(bandDistance);
            }
            if (!found || score < Real(bestScore)) {
                bestScore = Narrow(score);
                std::memcpy(pointOut, point, 12);
                bestIndex = index;
                std::memcpy(alongOut, &along, 4);
                found = true;
            }
        }
        return int(bestIndex);
    });
}
} // namespace nfs::world
