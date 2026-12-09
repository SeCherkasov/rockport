#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/ai/navigation/wroadsegment.h"
#include "game/world/roads/road_profile_storage.h"
#include "game/world/roads/road_network_publication.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/world/roads/road_segment_geometry.h"

#include "game/world/roads/roadspline.h"
#include "game/attrib/legacy/uspline.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::math {
bool SegmentsCrossXY(const void*, const void*, const void*, const void*);
}

namespace nfs::world {
namespace {

struct ControlTriple {
    unsigned words[3];
};

struct SplinePublication {
    const volatile unsigned* arguments;
    const RoadNodePositionPrefix* end;
    const RoadNodePositionPrefix* start;
    ControlTriple* endControl;
    ControlTriple* startControl;
    unsigned startWords[3];
    unsigned endY;
    unsigned endZ;
    unsigned roundedZ;
};

static_assert(offsetof(SplinePublication, arguments) == 0);
static_assert(offsetof(SplinePublication, end) == 4);
static_assert(offsetof(SplinePublication, start) == 8);
static_assert(offsetof(SplinePublication, endControl) == 0xc);
static_assert(offsetof(SplinePublication, startControl) == 0x10);
static_assert(offsetof(SplinePublication, startWords) == 0x14);
static_assert(offsetof(SplinePublication, endY) == 0x20);
static_assert(offsetof(SplinePublication, endZ) == 0x24);
static_assert(offsetof(SplinePublication, roundedZ) == 0x28);

// 7657A7..765833: keep three sums wide, preserve endpoint load/store order,
// and finish the last Y store with two actual row-pointer words pending.
__attribute__((naked, noipa)) void NFS_STDCALL PublishSpline(
    [[maybe_unused]] SplinePublication* publication) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi,-8\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%edi,-12\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebx,-16\n\t"
        "movl 16(%%esp),%%esi\n\t"
        "movl 4(%%esi),%%ecx\n\tmovl 8(%%esi),%%eax\n\t"
        "movl 12(%%esi),%%edi\n\tmovl 16(%%esi),%%ebx\n\t"
        "movl 4(%%ecx),%%edx\n\tflds (%%ecx)\n\tfadds (%%edi)\n\t"
        "movl %%edx,32(%%esi)\n\tmovl 8(%%ecx),%%edx\n\t"
        "flds 32(%%esi)\n\tmovl %%edx,36(%%esi)\n\tfadds 4(%%edi)\n\t"
        "movl (%%eax),%%edx\n\tflds 36(%%esi)\n\t"
        "movl %%edx,20(%%esi)\n\tfadds 8(%%edi)\n\t"
        "movl 4(%%eax),%%edx\n\tmovl %%edx,24(%%esi)\n\t"
        "movl 8(%%eax),%%edx\n\tfstps 40(%%esi)\n\t"
        "movl %%edx,28(%%esi)\n\tmovl 40(%%esi),%%edx\n\t"
        "fxch %%st(1)\n\tfstps (%%edi)\n\t"
        "movl %%edx,8(%%edi)\n\tfstps 4(%%edi)\n\t"
        "flds 20(%%esi)\n\tfadds (%%ebx)\n\t"
        "flds 24(%%esi)\n\tfadds 4(%%ebx)\n\t"
        "flds 28(%%esi)\n\tfadds 8(%%ebx)\n\t"
        "fstps 40(%%esi)\n\tmovl 40(%%esi),%%edx\n\t"
        "movl %%edx,8(%%ebx)\n\tfxch %%st(1)\n\tfstps (%%ebx)\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "fstps 4(%%ebx)\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl (%%esi),%%edx\n\tmovl 4(%%edx),%%ecx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[rows]\n\t.cfi_adjust_cfa_offset -16\n\t"
        "popl %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%ebx\n\t"
        "popl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%edi\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\t"
        "ret $4"
        : : [rows] "i"(&attrib::StoreFourRows_5d0bf0) : "memory");
}

struct BarrierBuildPacket {
    RoadSegmentSplineStorage* spline;
    const RoadSegmentGeometryPrefix* segment;
    volatile int* stage;
};
static_assert(offsetof(BarrierBuildPacket, spline) == 0);
static_assert(offsetof(BarrierBuildPacket, segment) == 4);
static_assert(offsetof(BarrierBuildPacket, stage) == 8);

// Native 76D7D5..76D7E4 arms its only credit after both Build words exist.
__attribute__((naked, noipa)) void NFS_STDCALL BuildWithCredit(
    [[maybe_unused]] const BarrierBuildPacket* packet) {
    asm volatile(
        "movl 4(%%esp),%%eax\n\tmovl 8(%%eax),%%edx\n\t"
        "pushl (%%eax)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 4(%%eax)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $0,(%%edx)\n\tcall %P[build]\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $4"
        : : [build] "i"(&RoadSegmentGeometry::BuildSpline) : "memory");
}

struct BarrierSampling {
    int length;
    int steps;
    unsigned stepWord;
    unsigned narrowLength;
    int roundedLength;
};
static_assert(offsetof(BarrierSampling, length) == 0);
static_assert(offsetof(BarrierSampling, steps) == 4);
static_assert(offsetof(BarrierSampling, stepWord) == 8);
static_assert(offsetof(BarrierSampling, narrowLength) == 12);
static_assert(offsetof(BarrierSampling, roundedLength) == 16);

// 76D7F1..76D84A: the established raw-ST0 integer-conversion entry consumes
// the still-wide product. FST32 is non-popping, and comparison uses C0/C2.
__attribute__((naked, noipa)) void NFS_STDCALL PrepareSampling(
    [[maybe_unused]] BarrierSampling* sampling) {
    asm volatile(
        "pushl %esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %esi,-8\n\t"
        "movl 8(%esp),%esi\n\tfildl (%esi)\n\t"
        "fmuls " NFS_ASM_AT(roadSegmentLengthScale, +0x0, 0x009b3a14) "\n\t" // 009B3A14
        "fmuls " NFS_ASM_AT(earlySharedFloat0p1, +0x0, 0x00890cd4) "\n\t" // 00890CD4
        "fsts 12(%esi)\n\tcall " NFS_ASM_TRUNCATE_X87 "\n\t"
        "movl %eax,16(%esi)\n\tfildl 16(%esi)\n\tfcoms 12(%esi)\n\t"
        "fnstsw %ax\n\ttestb $5,%ah\n\tjp 1f\n\t"
        "fadds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n"
        "1:\n\tcall " NFS_ASM_TRUNCATE_X87 "\n\t"
        "cmpl $4,%eax\n\tjg 2f\n\tmovl $4,%eax\n"
        "2:\n\tmovl %eax,4(%esi)\n\tfildl 4(%esi)\n\t"
        "fdivrs " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\tfstps 8(%esi)\n\t"
        "popl %esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %esi\n\t"
        "ret $4");
}

struct SplineSamplePacket {
    RoadSegmentSplineStorage* spline;
    const BarrierSampling* sampling;
    int index;
    unsigned* output;
};
static_assert(offsetof(SplineSamplePacket, spline) == 0);
static_assert(offsetof(SplineSamplePacket, sampling) == 4);
static_assert(offsetof(SplineSamplePacket, index) == 8);
static_assert(offsetof(SplineSamplePacket, output) == 12);

// FILD precedes both outgoing words; FMUL follows them and FSTP writes the
// actual parameter word. No C++ float parameter introduces an earlier store.
__attribute__((naked, noipa)) void NFS_STDCALL EvaluateSample(
    [[maybe_unused]] const SplineSamplePacket* packet) {
    asm volatile(
        "movl 4(%%esp),%%eax\n\tmovl 4(%%eax),%%edx\n\t"
        "fildl 8(%%eax)\n\t"
        "pushl 12(%%eax)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "fmuls 8(%%edx)\n\tmovl (%%eax),%%ecx\n\tfstps (%%esp)\n\t"
        "call %P[evaluate]\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [evaluate] "i"(&memory::USpline_EvaluateSpline) : "memory");
}

void ProjectSample(const unsigned (&sample)[4], RoadPlanarPoint& point) {
    // Native stores the negated X as Y before publishing the raw Z as X.
    asm volatile("flds %[x]\n\tfchs\n\tmovl %[z],%%eax\n\t"
                 "fstps %[y]\n\tmovl %%eax,%[planarX]"
                 : [y] "=m"(point.y), [planarX] "=m"(point.x)
                 : [x] "m"(sample[0]), [z] "m"(sample[2])
                 : "eax", "st", "memory");
}

struct BarrierWork {
    const volatile unsigned* arguments;
    RoadSegmentSplineStorage spline;
    volatile int stage;
    unsigned char answer;
};

void ReleaseBarrierSpline(void* payload) {
    auto& work = *static_cast<BarrierWork*>(payload);
    if (work.stage == 0) {
        work.stage = -1;
        work.spline.Destroy();
    }
}

bool TestBarrierChords(BarrierWork& work, const BarrierSampling& sampling) {
    // 76D850 reads the actual incoming S+8 only after the sampling step store.
    const auto* barrier = reinterpret_cast<const RoadBarrier*>(work.arguments[1]);
    RoadPlanarPoint points[2];
    int index = 0;
    do {
        unsigned sample[4];
        const SplineSamplePacket packet{&work.spline, &sampling, index, sample};
        EvaluateSample(&packet);
        const unsigned slot = static_cast<unsigned>(index) & 1u;
        ProjectSample(sample, points[slot]);
        if (index > 0 && math::SegmentsCrossXY(
                &barrier->ends[0], &barrier->ends[1],
                &points[slot], &points[slot ^ 1u])) {
            return true;
        }
        // Native INC is low32 arithmetic followed by a signed comparison.
        index = __builtin_bit_cast(int, static_cast<unsigned>(index) + 1u);
    } while (index <= sampling.steps);
    return false;
}

void RunBarrierTest(void* payload) {
    auto& work = *static_cast<BarrierWork*>(payload);
    work.spline.Initialize();
    // 76D7CA: constructor callbacks precede this actual incoming S+4 read.
    const auto* segment = reinterpret_cast<const RoadSegmentGeometryPrefix*>(
        work.arguments[0]);
    const BarrierBuildPacket packet{&work.spline, segment, &work.stage};
    BuildWithCredit(&packet);

    const volatile RoadSegmentGeometryPrefix& record = *segment;
    BarrierSampling sampling;
    sampling.length = record.length;
    PrepareSampling(&sampling);
    const bool crossed = TestBarrierChords(work, sampling);
    // Both native exits disarm before the normal destructor, then publish AL.
    work.stage = -1;
    work.spline.Destroy();
    work.answer = crossed ? 1u : 0u;
}

} // namespace

void NFS_STDCALL RoadSegmentGeometry::BuildSplineArguments(
    const volatile unsigned* words) {
    const auto* segment = reinterpret_cast<const RoadSegmentGeometryPrefix*>(words[0]);
    ControlTriple endControl;
    math::UnpackScaledDirection(segment, reinterpret_cast<float*>(endControl.words));
    ControlTriple startControl;
    ai::WRoadSegment::StartControl(reinterpret_cast<const ai::WRoadSegment*>(segment),
                                 reinterpret_cast<float*>(startControl.words));

    const volatile RoadSegmentGeometryPrefix& record = *segment;
    const unsigned endIndex = record.endNode;
    const unsigned startIndex = record.startNode;
    const unsigned nodes = ::nfs::world::VolatileRoadNetwork().nodes;
    const auto* end = reinterpret_cast<const RoadNodePositionPrefix*>(nodes + endIndex * 0x20u);
    const auto* start = reinterpret_cast<const RoadNodePositionPrefix*>(nodes + startIndex * 0x20u);
    SplinePublication publication;
    publication.arguments = words;
    publication.end = end;
    publication.start = start;
    publication.endControl = &endControl;
    publication.startControl = &startControl;
    PublishSpline(&publication);
}

unsigned char NFS_STDCALL RoadSegmentGeometry::CrossesBarrierArguments(
    const volatile unsigned* words) {
    BarrierWork work;
    work.arguments = words;
    work.stage = -1;
    platform::RunWithRuntimeCleanup(RunBarrierTest, ReleaseBarrierSpline, &work);
    return work.answer;
}

__attribute__((naked)) void NFS_STDCALL RoadSegmentGeometry::BuildSpline(
    [[maybe_unused]] const RoadSegmentGeometryPrefix* segment,
    [[maybe_unused]] RoadSegmentSplineStorage* spline) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tret $8"
                 : : [run] "i"(&BuildSplineArguments) : "memory");
}

__attribute__((naked)) unsigned char NFS_THISCALL RoadSegmentGeometry::CrossesBarrier(
    [[maybe_unused]] void* network,
    [[maybe_unused]] const RoadSegmentGeometryPrefix* segment,
    [[maybe_unused]] const RoadBarrier* barrier) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tret $8"
                 : : [run] "i"(&CrossesBarrierArguments) : "memory");
}

} // namespace nfs::world
