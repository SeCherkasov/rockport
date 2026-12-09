#include "game/world/roads/wroadnav.h"
#include "game/world/roads/road_network_publication.h"
#include "game/world/roads/road_projection.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/world/roads/roadspline.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai { bool NFS_THISCALL WRoadNode_IsSegment(void*, unsigned short); }

// 0x00777f50: path reads and wide distances retain the original acceptance order.
// The temporary spline becomes cleanup-owned after its constructor returns.
namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00765770: two stack words, ret 0x8, incoming ECX unused.
using BuildFn = void NFS_STDCALL(void* segment,
                                  void* spline);


// 0x007646F0 WRoadNode::IsSegment: thiscall, one stack word, `ret 0x4`. Ours.
using IsSegmentFn = bool NFS_THISCALL(void* self, unsigned short key);


// Twenty-two bytes to a segment record, thirty-two to a node. Both strides
// are the original's own -- `imul eax,eax,0x16` and `shl edi,0x5`.
inline unsigned char* SegmentAt(unsigned short index) {
    return reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments) + index * 0x16u;
}

inline unsigned char* NodeAt(unsigned short index) {
    return reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().nodes) + (index << 5);
}

}  // namespace

namespace {
struct PathLifetime {
    WRoadNav* nav;
    const float* point;
    float* closest;
    float* tangent;
    unsigned short* segment;
    float* parameter;
    volatile bool splineReady;
    bool found;
    math::USpline spline;
};
void ReleasePathSpline(void* payload) {
    auto& lifetime = *static_cast<PathLifetime*>(payload);
    if (lifetime.splineReady) {
        lifetime.splineReady = false;
        lifetime.spline.Destroy();
    }
}
void FindClosestPath(void* payload) {
    auto& lifetime = *static_cast<PathLifetime*>(payload);
    WRoadNav* const nav = lifetime.nav;
    const float* const point = lifetime.point;
    float* const closest = lifetime.closest;
    float* const tangent = lifetime.tangent;
    unsigned short* const segment = lifetime.segment;
    float* const parameter = lifetime.parameter;
    const RoadRecordSource records{
        nullptr,
        [](void*) -> const unsigned char* {
            return reinterpret_cast<const unsigned char*>(VolatileRoadNetwork().nodes);
        },
        [](void*) -> const unsigned char* {
            return reinterpret_cast<const unsigned char*>(VolatileRoadNetwork().segments);
        }};
    const RoadPathSource pathSource{
        nav,
        [](void* context) -> const unsigned short* {
            return static_cast<WRoadNav*>(context)->pathSegments;
        },
        [](void* context) -> int {
            return static_cast<WRoadNav*>(context)->field_2e0;
        }};
    RoadPathSelection selected;
    if (!SelectClosestRoadPath(records, pathSource, point, selected)) return;
    const int best_index = selected.index;
    const float best_parameter = selected.parameter;
    const unsigned* best_point = selected.point;

    // 0x0077806C. The segment the path names there, and the two nodes its
    // record is strung between.
    const unsigned short* const path = nav->pathSegments;
    const unsigned short chosen = path[best_index];
    unsigned char* const record = SegmentAt(chosen);
    unsigned char* const from = NodeAt(At<unsigned short>(record, 0x0));
    unsigned char* const to = NodeAt(At<unsigned short>(record, 0x2));
    const unsigned short after =
        best_index < nav->field_2e0 - 1
            ? path[best_index + 1]
            : static_cast<unsigned short>(0xffffu);
    const unsigned short before =
        best_index > 0 ? path[best_index - 1]
                       : static_cast<unsigned short>(0xffffu);

    math::USpline* const spline = &lifetime.spline;
    spline->Initialize();
    lifetime.splineReady = true;
    ::nfs::Named<BuildFn>(&BuildSegmentSpline_765770)(record, spline);

    // EvaluateTangent writes a four-float vector, including its W slot.
    float bent[4];
    spline->Tangent(__builtin_bit_cast(unsigned, best_parameter), bent);

    if (tangent != nullptr) {
        __builtin_memcpy(tangent, bent, 3 * sizeof(float));

        // 0x00778124. The path runs through the segment the other way when
        // the node the record starts at is the one the next segment leaves
        // from, or when the node it ends at owns the segment before. Only
        // then is the tangent turned round.
        bool backwards = false;
        const int listed = At<unsigned char>(from, 0x10);
        const unsigned short* const owned = &At<unsigned short>(from, 0x12);
        for (int probe = 0; probe < listed; ++probe) {
            if (owned[probe] == after) {
                backwards = true;
                break;
            }
        }
        if (!backwards) {
            backwards = ::nfs::Named<IsSegmentFn>(&::nfs::ai::WRoadNode_IsSegment)(to, before);
        }
        if (backwards) {
            tangent[0] = -tangent[0];
            tangent[1] = -tangent[1];
            tangent[2] = -tangent[2];
        }
    }

    if (segment != nullptr) {
        *segment = chosen;
    }
    if (closest != nullptr) {
        __builtin_memcpy(closest, best_point, 3 * sizeof(unsigned));
    }
    if (parameter != nullptr) {
        __builtin_memcpy(parameter, &best_parameter, sizeof best_parameter);
    }

    ReleasePathSpline(payload);
    lifetime.found = true;

}
}  // namespace

bool WRoadNav::FindClosestOnPath(const float* point, float* closest,
    float* tangent, unsigned short* segment, float* parameter) {
    PathLifetime lifetime;
    lifetime.nav = this;
    lifetime.point = point;
    lifetime.closest = closest;
    lifetime.tangent = tangent;
    lifetime.segment = segment;
    lifetime.parameter = parameter;
    lifetime.splineReady = false;
    lifetime.found = false;
    platform::RunWithRuntimeCleanup(FindClosestPath, ReleasePathSpline, &lifetime);
    return lifetime.found;
}
}  // namespace nfs::world
