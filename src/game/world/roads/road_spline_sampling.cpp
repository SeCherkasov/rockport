#include "game/ai/navigation/wroadsegment.h"
#include "game/world/roads/road_network_publication.h"
#include "game/world/roads/road_segment_queries.h"
#include "game/world/roads/road_spline_sampling.h"

#include "game/attrib/legacy/uspline.h"
#include "game/math/legacy/linepoint.h"
#include "game/world/roads/roadspline.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs::world {
namespace {

struct SplineCacheStorage {
    RoadSegmentSplineStorage spline;
    unsigned guard;
};
static_assert(offsetof(SplineCacheStorage, guard) == 0x70);
static_assert(sizeof(SplineCacheStorage) == 0x74);

constinit SplineCacheStorage curveCache{};
constinit SplineCacheStorage tangentCache{};
constinit SplineCacheStorage segmentTangentCache{};

struct SplineCacheView {
    RoadSegmentSplineStorage* spline;
    volatile unsigned* guard;
    void* (*finalizer)();
};

SplineCacheView CurveCache() {
    auto& cache = curveCache;
    return {&cache.spline, &cache.guard, &RoadSplineSampling::ReleaseCurveCache};
}

SplineCacheView TangentCache() {
    auto& cache = tangentCache;
    return {&cache.spline, &cache.guard, &RoadSplineSampling::ReleaseTangentCache};
}

SplineCacheView SegmentTangentCache() {
    auto& cache = segmentTangentCache;
    return {&cache.spline, &cache.guard, &RoadSplineSampling::ReleaseSegmentTangentCache};
}

struct CacheInitialization {
    SplineCacheView cache;
    volatile int stage;
};
static_assert(offsetof(CacheInitialization, cache) == 0);
static_assert(offsetof(CacheInitialization, stage) == 12);
static_assert(offsetof(SplineCacheView, finalizer) == 8);

// The registration word is removed before the initializer credit is disarmed.
__attribute__((naked, noipa)) void NFS_STDCALL RegisterFinalizer(
    [[maybe_unused]] CacheInitialization* initialization) {
    asm volatile(
        "pushl %esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %esi,-8\n\t"
        "movl 8(%esp),%esi\n\tpushl 8(%esi)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(8150512) "\n\t"
        "addl $4,%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "movl $-1,12(%esi)\n\t"
        "popl %esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %esi\n\t"
        "ret $4");
}

void InitializeCache(void* payload) {
    auto& initialization = *static_cast<CacheInitialization*>(payload);
    initialization.stage = 0;
    initialization.cache.spline->Initialize();
    RegisterFinalizer(&initialization);
}

void RollBackCacheGuard(void* payload) {
    auto& initialization = *static_cast<CacheInitialization*>(payload);
    if (initialization.stage == 0) {
        initialization.stage = -1;
        volatile unsigned& guard = *initialization.cache.guard;
        guard = guard & ~1u;
    }
}

void EnsureCache(const SplineCacheView& cache) {
    // Native tests only the low byte, but modifies the full guard word.
    const auto* lowGuard = reinterpret_cast<const volatile unsigned char*>(cache.guard);
    if ((*lowGuard & 1u) == 0) {
        *cache.guard = *cache.guard | 1u;
        CacheInitialization initialization{cache, -1};
        platform::RunWithRuntimeCleanup(InitializeCache, RollBackCacheGuard, &initialization);
    }
}

struct ControlTriple { unsigned words[3]; };
struct CurvePublication {
    const volatile unsigned* arguments;
    ControlTriple* endControl;
    ControlTriple* startControl;
    RoadSegmentSplineStorage* spline;
    unsigned startWords[3];
    unsigned endY;
    unsigned endZ;
    unsigned roundedZ;
};
static_assert(offsetof(CurvePublication, arguments) == 0);
static_assert(offsetof(CurvePublication, endControl) == 4);
static_assert(offsetof(CurvePublication, startControl) == 8);
static_assert(offsetof(CurvePublication, spline) == 12);
static_assert(offsetof(CurvePublication, startWords) == 16);
static_assert(offsetof(CurvePublication, endY) == 28);
static_assert(offsetof(CurvePublication, endZ) == 32);
static_assert(offsetof(CurvePublication, roundedZ) == 36);

// 76E141..76E1DB: endpoint cells are borrowed late, with three sums wide.
// The last start Y is stored while two actual row-pointer words are pending.
__attribute__((naked, noipa)) void NFS_STDCALL PublishCurve(
    [[maybe_unused]] CurvePublication* publication) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi,-8\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%edi,-12\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebx,-16\n\t"
        "movl 16(%%esp),%%esi\n\tmovl (%%esi),%%edx\n\t"
        "movl 4(%%esi),%%edi\n\tmovl 8(%%esi),%%ebx\n\t"
        "movl 4(%%edx),%%eax\n\tmovl 4(%%eax),%%edx\n\t"
        "flds (%%eax)\n\tfadds (%%edi)\n\tmovl 8(%%eax),%%ecx\n\t"
        "movl %%edx,28(%%esi)\n\tflds 28(%%esi)\n\tfadds 4(%%edi)\n\t"
        "movl %%ecx,32(%%esi)\n\tflds 32(%%esi)\n\t"
        "movl (%%esi),%%edx\n\tmovl (%%edx),%%ecx\n\tfadds 8(%%edi)\n\t"
        "movl (%%ecx),%%edx\n\tmovl %%edx,16(%%esi)\n\t"
        "movl 4(%%ecx),%%edx\n\tfstps 36(%%esi)\n\t"
        "movl %%edx,20(%%esi)\n\tmovl 8(%%ecx),%%edx\n\t"
        "fxch %%st(1)\n\tfstps (%%edi)\n\tmovl %%edx,24(%%esi)\n\t"
        "movl 36(%%esi),%%edx\n\tfstps 4(%%edi)\n\tmovl %%edx,8(%%edi)\n\t"
        "flds 16(%%esi)\n\tfadds (%%ebx)\n\tflds 20(%%esi)\n\tfadds 4(%%ebx)\n\t"
        "flds 24(%%esi)\n\tfadds 8(%%ebx)\n\tfstps 36(%%esi)\n\t"
        "movl 36(%%esi),%%edx\n\tmovl %%edx,8(%%ebx)\n\tfxch %%st(1)\n\t"
        "fstps (%%ebx)\n\tpushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tfstps 4(%%ebx)\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tmovl 12(%%esi),%%ecx\n\t"
        "call %P[rows]\n\t.cfi_adjust_cfa_offset -16\n\t"
        "popl %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%ebx\n\t"
        "popl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%edi\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\tret $4"
        : : [rows] "i"(&attrib::StoreFourRows_5d0bf0) : "memory");
}

struct EvaluationPublication {
    RoadSegmentSplineStorage* spline;
    const volatile unsigned* amountCell;
    const volatile unsigned* outputCell;
    unsigned sample[4];
};
static_assert(offsetof(EvaluationPublication, spline) == 0);
static_assert(offsetof(EvaluationPublication, amountCell) == 4);
static_assert(offsetof(EvaluationPublication, outputCell) == 8);
static_assert(offsetof(EvaluationPublication, sample) == 12);

// Curve reads its original amount cell here; tangent uses the held raw word.
// In both cases output is read after evaluation and the first sample load.
template <auto Evaluate>
__attribute__((naked, noipa)) RoadNodePositionPrefix* NFS_STDCALL EvaluateAndPublish(
    [[maybe_unused]] EvaluationPublication* publication) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi,-8\n\t"
        "movl 8(%%esp),%%esi\n\tmovl 4(%%esi),%%eax\n\tmovl (%%eax),%%edx\n\t"
        "leal 12(%%esi),%%ecx\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tmovl (%%esi),%%ecx\n\t"
        "call %P[evaluate]\n\t.cfi_adjust_cfa_offset -8\n\t"
        "movl 12(%%esi),%%ecx\n\tmovl 8(%%esi),%%eax\n\tmovl (%%eax),%%eax\n\t"
        "movl 16(%%esi),%%edx\n\tmovl %%ecx,(%%eax)\n\t"
        "movl 20(%%esi),%%ecx\n\tmovl %%edx,4(%%eax)\n\tmovl %%ecx,8(%%eax)\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\tret $4"
        : : [evaluate] "i"(Evaluate) : "memory");
}

struct PointQuery {
    const volatile unsigned* arguments;
    const RoadSplineSegmentPrefix* segment;
    unsigned amountWord;
    unsigned network;
};
static_assert(offsetof(PointQuery, arguments) == 0);
static_assert(offsetof(PointQuery, segment) == 4);
static_assert(offsetof(PointQuery, amountWord) == 8);
static_assert(offsetof(PointQuery, network) == 12);

// 77B81E..77B845: point first, held amount/segment, then network sample.
__attribute__((naked, noipa)) void NFS_STDCALL SampleInitialPoint(
    [[maybe_unused]] PointQuery* query) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi,-8\n\t"
        "movl 8(%%esp),%%esi\n\tmovl (%%esi),%%eax\n\t"
        "movl 8(%%eax),%%edx\n\tmovl 4(%%eax),%%ecx\n\tmovl (%%eax),%%eax\n\t"
        "movl %%ecx,8(%%esi)\n\tmovl %%eax,4(%%esi)\n\t"
        "movl " NFS_ASM_AT(nfs_world_road_network_publication, +0x00, 0x009b38b4) ",%%ecx\n\tmovl %%ecx,12(%%esi)\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 8(%%esi)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[point]\n\t.cfi_adjust_cfa_offset -12\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\tret $4"
        : : [point] "i"(&RoadSegmentQueries::PointOnSegment) : "memory");
}

// Direction stays an actual caller cell until the straight branch is chosen.
__attribute__((naked, noipa)) void NFS_STDCALL SampleStraightDirection(
    [[maybe_unused]] const PointQuery* query) {
    asm volatile(
        "movl 4(%%esp),%%eax\n\tmovl (%%eax),%%edx\n\t"
        "movl 12(%%edx),%%ecx\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 4(%%eax)\n\t.cfi_adjust_cfa_offset 4\n\tmovl 12(%%eax),%%ecx\n\t"
        "call %P[forward]\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [forward] "i"(&ai::WRoadSegment::ForwardDirection) : "memory");
}

// 77404F..774060: point is pending before the actual start word is read.
__attribute__((naked, noipa)) void NFS_STDCALL SampleSegmentCurvePoint(
    [[maybe_unused]] const PointQuery* query) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi,-8\n\t"
        "movl 8(%%esp),%%esi\n\tmovl (%%esi),%%edx\n\t"
        "movl 16(%%edx),%%eax\n\tmovl 4(%%edx),%%ecx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tmovl (%%edx),%%eax\n\t"
        "pushl 8(%%esi)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 4(%%esi)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[curve]\n\t"
        ".cfi_adjust_cfa_offset -20\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\tret $4"
        : : [curve] "i"(&RoadSplineSampling::EvaluateCurve) : "memory");
}

// 77406F..77409C: each component rereads the original amount cell.
// The destination is loaded after the first FLD, and source words stay fresh.
__attribute__((naked, noipa)) void NFS_STDCALL InterpolateSegmentPoint(
    [[maybe_unused]] const volatile unsigned* words) {
    asm volatile(
        "pushl %esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %esi,-8\n\t"
        "pushl %edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %edi,-12\n\t"
        "movl 12(%esp),%esi\n\tmovl (%esi),%eax\n\tmovl 4(%esi),%edx\n\t"
        "flds (%edx)\n\tmovl 16(%esi),%edi\n\tfsubs (%eax)\n\t"
        "fmuls 12(%esi)\n\tfadds (%eax)\n\tfstps (%edi)\n\t"
        "flds 4(%edx)\n\tfsubs 4(%eax)\n\tfmuls 12(%esi)\n\t"
        "fadds 4(%eax)\n\tfstps 4(%edi)\n\t"
        "flds 8(%edx)\n\tfsubs 8(%eax)\n\tfmuls 12(%esi)\n\t"
        "fadds 8(%eax)\n\tfstps 8(%edi)\n\t"
        "popl %edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %edi\n\t"
        "popl %esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %esi\n\tret $4");
}

// 77412E..774136: tangent is borrowed late; the early network is retained.
__attribute__((naked, noipa)) void NFS_STDCALL SampleSegmentStraightDirection(
    [[maybe_unused]] const PointQuery* query) {
    asm volatile(
        "movl 4(%%esp),%%eax\n\tmovl (%%eax),%%edx\n\t"
        "movl 20(%%edx),%%ecx\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 4(%%eax)\n\t.cfi_adjust_cfa_offset 4\n\tmovl 12(%%eax),%%ecx\n\t"
        "call %P[forward]\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [forward] "i"(&ai::WRoadSegment::ForwardDirection) : "memory");
}

} // namespace

void* RoadSplineSampling::ReleaseCurveCache() {
    return CurveCache().spline->Destroy();
}

void* RoadSplineSampling::ReleaseTangentCache() {
    return TangentCache().spline->Destroy();
}

void* RoadSplineSampling::ReleaseSegmentTangentCache() {
    return SegmentTangentCache().spline->Destroy();
}

RoadNodePositionPrefix* NFS_STDCALL RoadSplineSampling::EvaluateCurveArguments(
    const volatile unsigned* words) {
    const SplineCacheView cache = CurveCache();
    EnsureCache(cache);
    const auto* const segment = reinterpret_cast<const RoadSplineSegmentPrefix*>(words[2]);
    ControlTriple endControl;
    math::UnpackScaledDirection(segment, reinterpret_cast<float*>(endControl.words));
    ControlTriple startControl;
    ai::WRoadSegment::StartControl(reinterpret_cast<const ai::WRoadSegment*>(segment),
                                 reinterpret_cast<float*>(startControl.words));
    CurvePublication publication;
    publication.arguments = words;
    publication.endControl = &endControl;
    publication.startControl = &startControl;
    publication.spline = cache.spline;
    PublishCurve(&publication);
    EvaluationPublication evaluation;
    evaluation.spline = cache.spline;
    evaluation.amountCell = words + 3;
    evaluation.outputCell = words + 4;
    return EvaluateAndPublish<&memory::USpline_EvaluateSpline>(&evaluation);
}

void NFS_STDCALL RoadSplineSampling::SamplePointAndTangentArguments(
    const volatile unsigned* words) {
    PointQuery query;
    query.arguments = words;
    SampleInitialPoint(&query);
    const volatile RoadSplineSegmentPrefix& segment = *query.segment;
    if ((segment.flags & 1u) == 0) {
        SampleStraightDirection(&query);
        return;
    }
    const SplineCacheView cache = TangentCache();
    EnsureCache(cache);
    RoadSegmentGeometry::BuildSpline(&query.segment->geometry, cache.spline);
    EvaluationPublication evaluation;
    evaluation.spline = cache.spline;
    evaluation.amountCell = &query.amountWord;
    evaluation.outputCell = words + 3;
    EvaluateAndPublish<&memory::USpline_EvaluateTangent>(&evaluation);
}

void NFS_STDCALL RoadSplineSampling::SegmentPointAndTangentArguments(
    const volatile unsigned* words) {
    PointQuery query;
    query.arguments = words;
    query.amountWord = words[3];
    query.segment = reinterpret_cast<const RoadSplineSegmentPrefix*>(words[2]);
    const bool curvedPoint =
        (reinterpret_cast<const volatile RoadSplineSegmentPrefix*>(query.segment)->flags & 1u) != 0;
    query.network = ::nfs::world::VolatileRoadNetwork().bookkeeping;
    if (curvedPoint) SampleSegmentCurvePoint(&query);
    else InterpolateSegmentPoint(words);

    const volatile RoadSplineSegmentPrefix& segment = *query.segment;
    if ((segment.flags & 1u) == 0) {
        SampleSegmentStraightDirection(&query);
        return;
    }
    const SplineCacheView cache = SegmentTangentCache();
    EnsureCache(cache);
    RoadSegmentGeometry::BuildSpline(&query.segment->geometry, cache.spline);
    EvaluationPublication evaluation;
    evaluation.spline = cache.spline;
    evaluation.amountCell = &query.amountWord;
    evaluation.outputCell = words + 5;
    EvaluateAndPublish<&memory::USpline_EvaluateTangent>(&evaluation);
}

__attribute__((naked, noipa)) void NFS_STDCALL RoadSplineSampling::SegmentPointAndTangent(
    [[maybe_unused]] const RoadNodePositionPrefix* start,
    [[maybe_unused]] const RoadNodePositionPrefix* end,
    [[maybe_unused]] const RoadSplineSegmentPrefix* segment,
    [[maybe_unused]] unsigned amountWord, [[maybe_unused]] RoadNodePositionPrefix* point,
    [[maybe_unused]] RoadNodePositionPrefix* tangent) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[run]\n\t.cfi_adjust_cfa_offset -4\n\tret $24"
                 : : [run] "i"(&SegmentPointAndTangentArguments) : "memory");
}

// Preserve the existing six-word float-facing external entry without rounding.
__attribute__((naked, noipa)) void NFS_STDCALL SegmentPointAndTangent_774020(
    const float*, const float*, const void*, float, float*, float*) {
    asm volatile("jmp %P0" : : "i"(&RoadSplineSampling::SegmentPointAndTangent) : "memory");
}

__attribute__((naked)) RoadNodePositionPrefix* NFS_STDCALL RoadSplineSampling::EvaluateCurve(
    [[maybe_unused]] const RoadNodePositionPrefix* start,
    [[maybe_unused]] const RoadNodePositionPrefix* end,
    [[maybe_unused]] const RoadSplineSegmentPrefix* segment,
    [[maybe_unused]] unsigned amountWord, [[maybe_unused]] RoadNodePositionPrefix* output) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[run]\n\t.cfi_adjust_cfa_offset -4\n\tret $20"
                 : : [run] "i"(&EvaluateCurveArguments) : "memory");
}

__attribute__((naked)) void NFS_STDCALL RoadSplineSampling::SamplePointAndTangent(
    [[maybe_unused]] const RoadSplineSegmentPrefix* segment,
    [[maybe_unused]] unsigned amountWord, [[maybe_unused]] RoadNodePositionPrefix* point,
    [[maybe_unused]] RoadNodePositionPrefix* tangent) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[run]\n\t.cfi_adjust_cfa_offset -4\n\tret $16"
                 : : [run] "i"(&SamplePointAndTangentArguments) : "memory");
}

} // namespace nfs::world

NFS_BIND_CODE(0x00774020, nfs::world::SegmentPointAndTangent_774020);
NFS_DIAGNOSTIC_CODE(0x00774020, nfs::world::SegmentPointAndTangent_774020);
NFS_BIND_CODE(0x0088eee0, nfs::world::RoadSplineSampling::ReleaseSegmentTangentCache);
NFS_DIAGNOSTIC_CODE(0x0088eee0, nfs::world::RoadSplineSampling::ReleaseSegmentTangentCache);

NFS_BIND_CODE(0x0088eef0, nfs::world::RoadSplineSampling::ReleaseCurveCache);
NFS_DIAGNOSTIC_CODE(0x0088eef0, nfs::world::RoadSplineSampling::ReleaseCurveCache);
NFS_BIND_CODE(0x0088eed0, nfs::world::RoadSplineSampling::ReleaseTangentCache);
NFS_DIAGNOSTIC_CODE(0x0088eed0, nfs::world::RoadSplineSampling::ReleaseTangentCache);
