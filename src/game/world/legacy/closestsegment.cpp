#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/array/road_array_tables.h"
#include "game/containers/ordered_tree_sentinels.h"
#include "game/world/roads/road_profile_storage.h"
#include "game/world/roads/road_network_publication.h"
#include "game/world/spatial/wgrid_publication.h"
#include "game/world/roads/road_network_header_state.h"
#include "game/world/roads/road_segment_queries.h"
#include "game/world/roads/road_spline_sampling.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/world/roads/roadspline.h"
#include "game/world/roads/wroadnav.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

#include "game/memory/legacy/memory.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
long double UMath_Normalize(float* vector);
}  // namespace nfs::math
namespace nfs::world {
void NFS_THISCALL CollectCellsInBox_7736e0(void* self, const float* corners, void* sink);
}  // namespace nfs::world



// WRoadNav::FindClosestSegmentInd, zWorld2.obj: the road segment nearest to
// a position, weighed by how well the segment's run matches a heading.
// Callers: WRoadNav::InitAtPoint 0x007862D0 and WRoadNetwork::ResolveBarriers
// 0x007889D0 (world/wroadnetwork.cpp).

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline long double Wide(float value) { return value; }

// A float the original reads out of the image at the point of use.
inline long double Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}

constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);      // 0.0f
constexpr auto kOne = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);       // 1.0f
constexpr auto kHalf = NFS_DATA_LOCATION(sharedGeneralHalf);      // the lane-width factor
constexpr auto kHeadingCost = NFS_DATA_LOCATION(earlySharedFloatTen);
constexpr auto kBoxReach = NFS_DATA_LOCATION(rdata_008B5A9C);  // half the search box
constexpr auto kLaneScale = NFS_DATA_LOCATION(roadLaneProfileScale); // a variable in .data
// The lane profile used when a node has none (+0xE negative) or the node
// address is zero.
constexpr auto kDefaultProfile = NFS_DATA_LOCATION(defaultRoadLaneProfile);

// 0x0041B250: reserve in the segment-index vector, thiscall, one word.
using Closest785a00ReserveFn = void NFS_THISCALL(void* vector, int count);
// 0x007736E0: the grid cells a box touches, thiscall (the grid), two words.
using Closest785a00CellsFn = void NFS_THISCALL(void* grid, const float* box,
                                               void* cells);
// 0x00410220 UMath::Normalize, cdecl; the length is left on the register
// stack and dropped here.
using Closest785a00NormalizeFn = long double(float* vector);
// 0x0041C8A0: a tree head node out of gFastMem; cdecl, no arguments (the
// original's `lea ecx` before it is not read).
using Closest785a00HeadFn = void*();
// 0x00438750: insert into the set of segment indices, thiscall, two words.
using Closest785a00InsertFn = void* NFS_THISCALL(void* set, void* result,
                                                 const void* key);
// 0x005C5E80: fsqrt of one float, cdecl, answered wide.
using Closest785a00SqrtFn = long double(float value);
// 0x00436150: erase a range of the set, thiscall, three words.
using Closest785a00EraseFn = void* NFS_THISCALL(void* set, void* result,
                                                void* first, void* last);
// 0x005D0370 FastMem_Free, thiscall on gFastMem, three words.
// 0x0042CBF0: the segment-index vector's destructor, thiscall.
using Closest785a00DestroyFn = void NFS_THISCALL(void* vector);

// The successor of a set node, as the original expands it inline
// (0x007861F1..0x0078624C): +0x0 left, +0x4 parent, +0x8 right, +0xF the
// nil flag.
void* NextNode785a00(void* node) {
    if (At<unsigned char>(node, 0xf) != 0) {
        return node;
    }
    void* const right = At<void*>(node, 0x8);
    if (At<unsigned char>(right, 0xf) == 0) {
        void* found = right;
        void* left = At<void*>(found, 0x0);
        while (At<unsigned char>(left, 0xf) == 0) {
            found = left;
            left = At<void*>(found, 0x0);
        }
        return found;
    }
    void* parent = At<void*>(node, 0x4);
    while (At<unsigned char>(parent, 0xf) == 0 &&
           node == At<void*>(parent, 0x8)) {
        node = parent;
        parent = At<void*>(parent, 0x4);
    }
    return parent;
}

// A lane-profile word: the high fourteen bits signed, or the next fourteen
// (`shl 0xE; sar 0x12`).
inline int HighField785a00(unsigned char* profile, int index) {
    return static_cast<int>(At<unsigned>(profile, 4u + index * 4u)) >> 18;
}
inline int LowField785a00(unsigned char* profile, int index) {
    return static_cast<int>(At<unsigned>(profile, 4u + index * 4u) << 14) >>
           18;
}

}  // namespace

// 0x00785A00, 2247 bytes. thiscall (the navigator), five words (position,
// heading, heading weight, the point out, the place along the segment out),
// `ret 0x14`. The answer is the index of the best segment as a signed
// halfword (-1 when none), or rather its sign extension in eax.
//
// 0x00785A1B..0x00785AEA: the index vector (tag 0x00891594, room for 0x40)
//   is filled with the grid cells of the box position +/- the reach in x and
//   z (y zero, the fourth words left alone).
// 0x00785AEF..0x00785B1B: the heading is copied and normalised.
// 0x00785B25..0x00785BDA: a set gets every segment key of those cells.
// 0x00785BF0..0x00785C84: per key in order: out-of-range keys and those the
//   navigator's four flags (+0x54, +0x51, +0x52, +0x53) exclude by the
//   segment's flags (+0xA) are passed over.
// 0x00785C8A..0x00785D96: the nearest point of the segment line; a curved
//   segment (+0xB bit 0) is refined on its spline twice (span 1.0, then
//   0.25, the first answer dropped), a straight one takes the plain
//   distance.
// 0x00785D99..0x0078619D: with a positive weight, the score is the
//   distance to the segment's lane band plus the weighted heading mismatch.
// 0x007861A1..0x007861E9: the best score so far is kept, with its point,
//   index and place.
// 0x00786254..0x007862A5: the set is emptied, its head goes back to
//   gFastMem, the vector is destroyed.
int NFS_THISCALL FindClosestSegment_785a00(void* self, const float* position,
                                           const float* heading, float weight,
                                           float* pointOut, float* alongOut) {
    auto* const nav = static_cast<WRoadNav*>(self);
    void* const network = ::nfs::world::PublishedWGrid().activeGrid;
    unsigned bestIndex = 0xffffffffu;
    bool found = false;
    volatile float bestScore = 20000.0f;

    unsigned cells[4];
    cells[0] = NFS_AT(roadCellArrayTable);
    cells[1] = 0;
    cells[2] = 0;
    cells[3] = 0;
    ::nfs::CodeAt<Closest785a00ReserveFn>(0x0041b250u)(cells, 0x40);

    float box[8];
    box[0] = static_cast<float>(Wide(position[0]) - Constant(NFS_LOCATION_ADDRESS(kBoxReach)));
    box[5] = 0.0f;
    box[1] = 0.0f;
    box[2] = static_cast<float>(Wide(position[2]) - Constant(NFS_LOCATION_ADDRESS(kBoxReach)));
    box[4] = static_cast<float>(Wide(position[0]) + Constant(NFS_LOCATION_ADDRESS(kBoxReach)));
    box[6] = static_cast<float>(Wide(position[2]) + Constant(NFS_LOCATION_ADDRESS(kBoxReach)));
    ::nfs::Named<Closest785a00CellsFn>(&::nfs::world::CollectCellsInBox_7736e0)(
        ::nfs::world::PublishedWGrid().activeGrid, box, cells);

    float direction[3];
    __builtin_memcpy(direction, heading, sizeof direction);
    ::nfs::Named<Closest785a00NormalizeFn>(&::nfs::math::UMath_Normalize)(direction);

    unsigned tree[3];
    void* const head = ::nfs::Named<Closest785a00HeadFn>(&::nfs::containers::AllocateSentinel_41c8a0)();
    tree[1] = reinterpret_cast<unsigned>(head);
    At<unsigned char>(head, 0xf) = 1;
    At<void*>(head, 0x4) = head;
    At<void*>(head, 0x0) = head;
    At<void*>(head, 0x8) = head;
    tree[2] = 0;

    for (unsigned* entry = reinterpret_cast<unsigned*>(cells[1]);
         entry != reinterpret_cast<unsigned*>(cells[1]) + cells[3]; ++entry) {
        void* const cell = At<void**>(network, 0x20)[*entry];
        if (cell == nullptr) {
            continue;
        }
        const unsigned count = At<unsigned char>(cell, 0xb);
        for (unsigned i = 0; i < count; ++i) {
            unsigned key = At<unsigned>(
                cell, 0x14u + At<unsigned short>(cell, 0x12) + i * 4u);
            unsigned inserted[2];
            ::nfs::CodeAt<Closest785a00InsertFn>(0x00438750u)(tree, inserted,
                                                              &key);
        }
    }

    void* node = At<void*>(reinterpret_cast<void*>(tree[1]), 0x0);
    while (node != reinterpret_cast<void*>(tree[1])) {
        const unsigned index = At<unsigned short>(node, 0xc);
        do {
            if (static_cast<short>(index) >= static_cast<int>(::nfs::world::PublishedRoadNetworkCounts().segments)) {
                break;
            }
            unsigned char* const segment = reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments) +
                                           static_cast<short>(index) * 0x16;
            if (nav->field_54 != 0 &&
                (At<unsigned char>(segment, 0xa) & 1u) != 0) {
                break;
            }
            if (nav->field_51 != 0 &&
                ((At<unsigned short>(segment, 0xa) >> 15) & 1u) == 0) {
                break;
            }
            if (nav->field_52 != 0 &&
                ((At<unsigned char>(segment, 0xa) >> 1) & 1u) != 0) {
                break;
            }
            if (nav->field_53 != 0) {
                const unsigned flags = At<unsigned char>(segment, 0xa);
                if ((((flags >> 5) ^ (flags >> 1)) & 1u) != 0) {
                    break;
                }
            }

            unsigned char* const nodes = reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().nodes);
            float start[3];
            float end[3];
            __builtin_memcpy(start,
                             nodes + At<unsigned short>(segment, 0x0) * 0x20u,
                             sizeof start);
            __builtin_memcpy(end,
                             nodes + At<unsigned short>(segment, 0x2) * 0x20u,
                             sizeof end);
            float point[3];
            const volatile float intersect =
                RoadSegmentQueries::ProjectLine(start, end, position, point, 1);
            float along = intersect;

            long double score;
            if ((At<unsigned char>(segment, 0xb) & 1u) != 0) {
                RoadSegmentQueries::PointOnSegment(
                    segment, along, point);
                WRoadNav::FindClosestOnSpline(
                    position, point, &along, 1.0f,
                    At<short>(segment, 0x8));
                score = WRoadNav::FindClosestOnSpline(
                    position, point, &along, 0.25f,
                    At<short>(segment, 0x8));
            } else {
                const long double dx = Wide(position[0]) - point[0];
                const long double dy = Wide(position[1]) - point[1];
                const long double dz = Wide(position[2]) - point[2];
                const volatile float squared = dx * dx + dz * dz + dy * dy;
                score = ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(
                    squared);
            }

            if (Wide(weight) > Constant(NFS_LOCATION_ADDRESS(kZero))) {
                // 0x00785DB1..0x00785E21: the lane normal, the segment's
                // direction turned in the ground plane and normalised.
                float run[3];
                RoadSplineSampling::SamplePointAndTangent(
                    reinterpret_cast<const RoadSplineSegmentPrefix*>(segment),
                    __builtin_bit_cast(unsigned, along),
                    reinterpret_cast<RoadNodePositionPrefix*>(point),
                    reinterpret_cast<RoadNodePositionPrefix*>(run));
                const volatile float turned = -Wide(run[0]);
                float normal[3];
                __builtin_memcpy(&normal[0], &run[2], sizeof(float));
                normal[1] = 0.0f;
                normal[2] = turned;
                ::nfs::Named<Closest785a00NormalizeFn>(&::nfs::math::UMath_Normalize)(normal);

                // 0x00785E23..0x00785E73: the offset from the point, and
                // its reach along the normal, kept wide on the register
                // stack for the whole band loop.
                const volatile float offsetX = Wide(position[0]) - point[0];
                const volatile float offsetY = Wide(position[1]) - point[1];
                const volatile float offsetZ = Wide(position[2]) - point[2];
                const long double reach = Wide(offsetX) * normal[0] +
                                          Wide(normal[2]) * offsetZ +
                                          Wide(normal[1]) * offsetY;
                const volatile float reachRounded = reach;

                // 0x00785E79..0x00785F9C: the lane band at either end node:
                // both edges from the node's lane profile, read from the
                // side the segment's flags (+0xA bits 10 and 9) say.
                const unsigned laneFlags = At<unsigned short>(segment, 0xa);
                volatile float inner[2];
                volatile float outer[2];
                for (int end_index = 0; end_index < 2; ++end_index) {
                    const bool reversed =
                        (((end_index == 0) ? laneFlags >> 10 : laneFlags >> 9) &
                         1u) != 0;
                    const unsigned address =
                        ::nfs::world::PublishedRoadNetwork().nodes +
                        (static_cast<unsigned>(At<unsigned short>(
                             segment, end_index * 2u))
                         << 5);
                    unsigned char* profile =
                        reinterpret_cast<unsigned char*>(NFS_LOCATION_ADDRESS(kDefaultProfile));
                    if (address != 0) {
                        const short which = At<short>(
                            reinterpret_cast<void*>(address), 0xe);
                        if (which >= 0) {
                            profile = reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().profiles) +
                                      which * 0x40;
                        }
                    }
                    const int lanes = At<unsigned char>(profile, 0x0);
                    const int split = At<unsigned char>(profile, 0x1);

                    const int nearIndex = reversed ? lanes - 1 : 0;
                    const int nearSide = reversed ? lanes - split : split;
                    long double nearEdge = static_cast<long double>(
                                   HighField785a00(profile, nearIndex)) *
                               Global<float>(NFS_LOCATION_ADDRESS(kLaneScale));
                    if (nearSide > 0) {
                        nearEdge = -nearEdge;
                    }
                    inner[end_index] =
                        nearEdge - static_cast<long double>(
                                       LowField785a00(profile, nearIndex)) *
                                       Global<float>(NFS_LOCATION_ADDRESS(kLaneScale)) *
                                       Constant(NFS_LOCATION_ADDRESS(kHalf));

                    const int last = lanes - 1;
                    const int farIndex = reversed ? 0 : last;
                    const int farSide = reversed ? lanes - split : split;
                    long double farEdge = static_cast<long double>(
                                              HighField785a00(profile,
                                                              farIndex)) *
                                          Global<float>(NFS_LOCATION_ADDRESS(kLaneScale));
                    if (last < farSide) {
                        farEdge = -farEdge;
                    }
                    outer[end_index] =
                        farEdge + static_cast<long double>(
                                      LowField785a00(profile, farIndex)) *
                                      Global<float>(NFS_LOCATION_ADDRESS(kLaneScale)) *
                                      Constant(NFS_LOCATION_ADDRESS(kHalf));
                }

                // 0x00785FA2..0x00786010: the band at this place, and the
                // reach clamped into it (the excess over the band, minus
                // the wide reach).
                const volatile float upper =
                    (Wide(outer[1]) - outer[0]) * along + outer[0];
                const volatile float lower =
                    (Wide(inner[1]) - inner[0]) * along + inner[0];
                long double excess;
                if (Wide(reachRounded) > upper) {
                    excess = Wide(reachRounded) - upper;
                } else if (Wide(reachRounded) < lower) {
                    excess = Wide(reachRounded) - lower;
                } else {
                    excess = Constant(NFS_LOCATION_ADDRESS(kZero));
                }
                const long double shift = excess - reach;

                // 0x00786012..0x0078605A: the distance to the band.
                const long double bandX = Wide(normal[0]) * shift + offsetX;
                const long double bandY = Wide(normal[1]) * shift + offsetY;
                const long double bandZ = Wide(normal[2]) * shift + offsetZ;
                const volatile float bandSquared =
                    bandX * bandX + bandZ * bandZ + bandY * bandY;
                const volatile float bandDistance =
                    ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(
                        bandSquared);

                // 0x0078605E..0x0078614A: the segment's unit run between
                // its end nodes, against the heading.
                unsigned char* const ends = reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().nodes);
                float from[3];
                float to[3];
                __builtin_memcpy(from,
                                 ends +
                                     At<unsigned short>(segment, 0x0) * 0x20u,
                                 sizeof from);
                __builtin_memcpy(to,
                                 ends +
                                     At<unsigned short>(segment, 0x2) * 0x20u,
                                 sizeof to);
                volatile float edgeX = Wide(to[0]) - from[0];
                volatile float edgeY = Wide(to[1]) - from[1];
                const long double edgeZWide = Wide(to[2]) - from[2];
                const volatile float edgeZ = edgeZWide;
                const volatile float lengthSquared =
                    edgeZWide * edgeZ + Wide(edgeY) * edgeY +
                    Wide(edgeX) * edgeX;
                const long double length =
                    ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(
                        lengthSquared);
                long double runZ;
                if (length == Constant(NFS_LOCATION_ADDRESS(kZero))) {
                    runZ = edgeZ;
                } else {
                    const long double inverse = Constant(NFS_LOCATION_ADDRESS(kOne)) / length;
                    edgeX = Wide(edgeX) * inverse;
                    edgeY = Wide(edgeY) * inverse;
                    runZ = inverse * edgeZ;
                }
                long double facing = runZ * direction[2] +
                                     Wide(direction[1]) * edgeY +
                                     Wide(direction[0]) * edgeX;
                if ((At<unsigned char>(segment, 0xa) & 0x40u) == 0 &&
                    facing < Constant(NFS_LOCATION_ADDRESS(kZero))) {
                    facing = -facing;
                }
                score = (Constant(NFS_LOCATION_ADDRESS(kOne)) - facing) * Constant(NFS_LOCATION_ADDRESS(kHeadingCost)) *
                            weight +
                        bandDistance;
            }

            if (!found || score < bestScore) {
                bestScore = score;
                __builtin_memcpy(pointOut, point, sizeof point);
                bestIndex = index;
                __builtin_memcpy(alongOut, &along, sizeof along);
                found = true;
            }
        } while (false);
        node = NextNode785a00(node);
    }

    void* const root = reinterpret_cast<void*>(tree[1]);
    unsigned erased;
    ::nfs::CodeAt<Closest785a00EraseFn>(0x00436150u)(
        tree, &erased, At<void*>(root, 0x0), root);
    if (reinterpret_cast<void*>(tree[1]) != nullptr) {
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem,
            reinterpret_cast<void*>(tree[1]), 0x10u, nullptr);
    }
    ::nfs::CodeAt<Closest785a00DestroyFn>(0x0042cbf0u)(cells);
    return static_cast<short>(bestIndex);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00785a00, nfs::world::FindClosestSegment_785a00);
NFS_DIAGNOSTIC_CODE(0x00785a00, nfs::world::FindClosestSegment_785a00);
