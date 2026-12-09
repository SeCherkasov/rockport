#include "core/hook.h"
#include "game/world/roads/road_network_publication.h"
#include "game/world/roads/road_segment_queries.h"
#include "game/world/roads/road_nav_placement.h"

#include "game/world/roads/road_segment_geometry.h"
#include "game/world/roads/roadspline.h"
#include "game/world/roads/wroadnav.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {
namespace {

// A witnessed prefix, not the full 0x16-byte segment record.
struct PlacementSegmentPrefix {
    RoadSegmentGeometryPrefix geometry;
    unsigned char unk_06[2];
    short row;
    unsigned char unk_0a;
    unsigned char flags;
};
static_assert(offsetof(PlacementSegmentPrefix, row) == 8);
static_assert(offsetof(PlacementSegmentPrefix, flags) == 0xb);
static_assert(sizeof(PlacementSegmentPrefix) == 0xc);
static_assert(offsetof(WRoadNav, position) == 0x98);

struct PlacementWork {
    WRoadNav* navigator;
    volatile unsigned* arguments;
    const PlacementSegmentPrefix* segment;
    const float* point;
    float* hit;
    unsigned network;
};
static_assert(offsetof(PlacementWork, navigator) == 0);
static_assert(offsetof(PlacementWork, arguments) == 4);
static_assert(offsetof(PlacementWork, segment) == 8);
static_assert(offsetof(PlacementWork, point) == 12);
static_assert(offsetof(PlacementWork, hit) == 16);
static_assert(offsetof(PlacementWork, network) == 20);

// The wide intersection result survives the flags TEST and is then rounded
// into the original S+8 point argument cell. Point itself is already held.
__attribute__((naked, noipa)) unsigned char NFS_STDCALL IntersectAndRound(
    [[maybe_unused]] const PlacementWork* work) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi,-8\n\t"
        "movl 8(%%esp),%%esi\n\tpushl $1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 16(%%esi)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 12(%%esi)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 8(%%esi)\n\t.cfi_adjust_cfa_offset 4\n\tmovl 20(%%esi),%%ecx\n\t"
        "call %P[intersect]\n\t.cfi_adjust_cfa_offset -16\n\t"
        "movl 8(%%esi),%%eax\n\tmovl 4(%%esi),%%edx\n\t"
        "testb $1,11(%%eax)\n\tfstps 4(%%edx)\n\tsetne %%al\n\tmovzbl %%al,%%eax\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\tret $4"
        : : [intersect] "i"(&RoadSegmentQueries::ProjectSegment) : "memory");
}

// 77BEEE..77BEFE forwards the rounded argument word without a caller FLD.
__attribute__((naked, noipa)) void NFS_STDCALL SampleCurvedHit(
    [[maybe_unused]] const PlacementWork* work) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi,-8\n\t"
        "movl 8(%%esp),%%esi\n\tmovl 4(%%esi),%%eax\n\tmovl 4(%%eax),%%edx\n\t"
        "movl 20(%%esi),%%ecx\n\tpushl 16(%%esi)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 8(%%esi)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[point]\n\t.cfi_adjust_cfa_offset -12\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\tret $4"
        : : [point] "i"(&RoadSegmentQueries::PointOnSegment) : "memory");
}

// Five raw words to the established 77BCD0 boundary. The second row is read
// after that callback but before its unused ST0 result is discarded.
__attribute__((naked, noipa)) int NFS_STDCALL RefineAndReadNextRow(
    [[maybe_unused]] const PlacementWork* work, [[maybe_unused]] int row) {
    asm volatile(
        "pushl %esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %esi,-8\n\t"
        "movl 8(%esp),%esi\n\tpushl 12(%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $0x3f800000\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl 4(%esi),%edx\n\taddl $4,%edx\n\tpushl %edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 16(%esi)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 12(%esi)\n\t.cfi_adjust_cfa_offset 4\n\tmovl (%esi),%ecx\n\t"
        "call " NFS_ASM_CODE(7847120) "\n\t.cfi_adjust_cfa_offset -20\n\t"
        "movl 8(%esi),%eax\n\tmovswl 8(%eax),%eax\n\tfstp %st(0)\n\t"
        "popl %esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %esi\n\tret $8");
}

__attribute__((naked, noipa)) void NFS_STDCALL RefineAndDiscard(
    [[maybe_unused]] const PlacementWork* work, [[maybe_unused]] int row) {
    asm volatile(
        "pushl %esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %esi,-8\n\t"
        "movl 8(%esp),%esi\n\tpushl 12(%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $0x3e800000\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl 4(%esi),%edx\n\taddl $4,%edx\n\tpushl %edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 16(%esi)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 12(%esi)\n\t.cfi_adjust_cfa_offset 4\n\tmovl (%esi),%ecx\n\t"
        "call " NFS_ASM_CODE(7847120) "\n\t.cfi_adjust_cfa_offset -20\n\tfstp %st(0)\n\t"
        "popl %esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %esi\n\tret $8");
}

void RefineCurvedHit(const PlacementWork& work) {
    SampleCurvedHit(&work);
    const volatile PlacementSegmentPrefix& segment = *work.segment;
    const int firstRow = segment.row;
    const int secondRow = RefineAndReadNextRow(&work, firstRow);
    RefineAndDiscard(&work, secondRow);
}

// Preserve the full five-word packet to the accepted SeatOnLink boundary.
// The full index is read only after keep is physically pending on the stack.
__attribute__((naked, noipa)) void NFS_STDCALL PublishPlacement(
    [[maybe_unused]] const PlacementWork* work) {
    asm volatile(
        "pushl %esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %esi,-8\n\t"
        "movl 8(%esp),%esi\n\tmovl 4(%esi),%edx\n\t"
        "movl 12(%edx),%eax\n\tmovl 8(%edx),%ecx\n\tmovl 4(%edx),%edx\n\t"
        "pushl %eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl 4(%esi),%eax\n\tmovl (%eax),%eax\n\t"
        "pushl %ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 12(%esi)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %eax\n\t.cfi_adjust_cfa_offset 4\n\tmovl (%esi),%ecx\n\t"
        "call " NFS_ASM_CODE(7830832) "\n\t.cfi_adjust_cfa_offset -20\n\t"
        "popl %esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %esi\n\tret $4");
}

} // namespace

void NFS_STDCALL RoadNavPlacement::PlaceArguments(WRoadNav* navigator,
                                                volatile unsigned* words) {
    PlacementWork work;
    work.navigator = navigator;
    work.arguments = words;
    const unsigned table = ::nfs::world::VolatileRoadNetwork().segments;
    work.point = reinterpret_cast<const float*>(words[1]);
    const int index = *reinterpret_cast<const volatile short*>(words);
    const unsigned offset = static_cast<unsigned>(index) * 0x16u;
    work.segment = reinterpret_cast<const PlacementSegmentPrefix*>(table + offset);
    work.network = ::nfs::world::VolatileRoadNetwork().bookkeeping;
    work.hit = navigator->position;
    if (IntersectAndRound(&work) != 0) {
        RefineCurvedHit(work);
    }
    PublishPlacement(&work);
}

__attribute__((naked)) void NFS_THISCALL RoadNavPlacement::Place(
    [[maybe_unused]] WRoadNav* navigator, [[maybe_unused]] unsigned index,
    [[maybe_unused]] const float* point, [[maybe_unused]] const float* reference,
    [[maybe_unused]] unsigned keep) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $16"
        : : [run] "i"(&PlaceArguments) : "memory");
}

} // namespace nfs::world

NFS_BIND_CODE(0x0077beb0, nfs::world::RoadNavPlacement::Place);
NFS_DIAGNOSTIC_CODE(0x0077beb0, nfs::world::RoadNavPlacement::Place);
