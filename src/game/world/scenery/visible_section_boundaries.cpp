#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/world/scenery/visible_section_boundaries.h"

#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::math {
int PointInsideGrownRange(const float*, const float*, const float*, float);
bool NFS_REGPARM3 PointInsideRing(const void*, int, int, const void*);
float NFS_THISCALL DistanceOutside_7247e0(void*, const float*, float);
}

namespace nfs::world {
namespace {
using RawWord = unsigned __attribute__((may_alias));
static_assert(sizeof(SceneryBoundaryLinks) == 8);
static_assert(sizeof(SceneryBoundary) == 0x24);
static_assert(offsetof(SceneryBoundary, section) == 8);
static_assert(offsetof(SceneryBoundary, cornerCount) == 0x0a);
static_assert(offsetof(SceneryBoundary, lower) == 0x0c);
static_assert(offsetof(SceneryBoundary, upper) == 0x14);
static_assert(sizeof(NearestBoundaryArguments) == 8);
static_assert(sizeof(CollectBoundaryArguments) == 16);

volatile SceneryBoundaryLinks& Links(SceneryBoundaryLinks* node) {
    return *reinterpret_cast<volatile SceneryBoundaryLinks*>(node);
}
SceneryBoundary* Boundary(SceneryBoundaryLinks* links) {
    return reinterpret_cast<SceneryBoundary*>(links);
}
template<class T> T* Hold(T* value) {
    __asm__ volatile("" : "+r"(value) : : "memory");
    return value;
}

// The accepted thiscall2 provider returns ST0. Its caller compares that wide
// value before an accepted winner is rounded to F32. A normal float C++ call
// would permit premature FSTP32 transport. Keep the raw outgoing limit word.
__attribute__((naked)) long double ScoreBoundary(
    SceneryBoundary*, const float*, unsigned) {
    __asm__ volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "pushl 16(%%ebp)\n\tpushl 12(%%ebp)\n\tmovl 8(%%ebp),%%ecx\n\t"
        "call %P[score]\n\tpopl %%ebp\n\t.cfi_restore %%ebp\n\t"
        ".cfi_def_cfa %%esp,4\n\tret"
        : : [score] "i"(&math::DistanceOutside_7247e0) : "memory");
}
unsigned CompareScore(long double value, const volatile unsigned& limitBits) {
    unsigned short status;
    __asm__ volatile("fldt %[value]\n\tfcomps %[limit]\n\tfnstsw %%ax"
        : "=a"(status) : [value] "m"(value), [limit] "m"(limitBits)
        : "memory", "st");
    return status;
}
bool OrderedLess(unsigned status) { return (status & 0x0500u) == 0x0100u; }
bool OrderedEqual(unsigned status) { return (status & 0x4500u) == 0x4000u; }
unsigned RoundScore(long double value) {
    unsigned result;
    __asm__ volatile("fldt %[value]\n\tfstps %[result]"
        : [result] "=m"(result) : [value] "m"(value) : "st");
    return result;
}
void PublishScore(float* destination, unsigned bits) {
    // MOV, including for NaNs: this store can alias an incoming pointer cell.
    __builtin_memcpy(destination, &bits, sizeof(bits));
    __asm__ volatile("" : : : "memory");
}
} // namespace

bool VisibleSectionBoundaryQueries::Contains(SceneryBoundary& boundary,
                                            const float* point) {
    auto* held = Hold(&boundary);
    point = Hold(point);
    if (!math::PointInsideGrownRange(held->lower, held->upper, point, 0.0f))
        return false;
    const int count = reinterpret_cast<volatile SceneryBoundary*>(held)->cornerCount;
    const void* corners = reinterpret_cast<unsigned char*>(held) + sizeof(*held);
    return math::PointInsideRing(point, 0, count, corners);
}

void VisibleSectionBoundaryQueries::Promote(SceneryBoundary& boundary) {
    auto* node = &boundary.links;
    auto* next = Links(node).next;
    auto* previous = Links(node).previous;
    Links(previous).next = next;
    Links(next).previous = previous;
    auto* first = Links(&ring_).next;
    Links(&ring_).next = node;
    Links(first).previous = node;
    Links(node).previous = &ring_;
    Links(node).next = first;
}

SceneryBoundary* VisibleSectionBoundaryQueries::Nearest(
    volatile NearestBoundaryArguments& incoming) {
    auto* head = Hold(&ring_);
    auto* node = Links(head).next;
    unsigned bestBits = 0x4b18967fu; // 9999999.0f
    SceneryBoundary* chosen = nullptr;
    if (node != head) {
        const float* point = Hold(incoming.point);
        do {
            auto* boundary = Hold(Boundary(node));
            if (Contains(*boundary, point)) {
                Promote(*boundary);
                bestBits = 0;
                chosen = boundary;
                break;
            }
            const long double score = ScoreBoundary(boundary, point, bestBits);
            bool take = chosen == nullptr;
            if (!take) {
                const unsigned status = CompareScore(score, bestBits);
                take = OrderedLess(status) ||
                    (OrderedEqual(status) &&
                     reinterpret_cast<volatile SceneryBoundary*>(boundary)->section <
                     reinterpret_cast<volatile SceneryBoundary*>(chosen)->section);
            }
            if (take) {
                bestBits = RoundScore(score);
                chosen = boundary;
            }
            node = Links(node).next;
        } while (node != head);
    }
    float* destination = incoming.score;
    if (destination) PublishScore(destination, bestBits);
    return chosen;
}

SceneryBoundary* VisibleSectionBoundaryQueries::Find(
    volatile unsigned& actualPointBits) {
    auto* head = Hold(&ring_);
    const float* point = Hold(reinterpret_cast<const float*>(actualPointBits));
    auto* node = Links(head).next;
    while (node != head) {
        auto* boundary = Hold(Boundary(node));
        if (Contains(*boundary, point)) {
            Promote(*boundary);
            return boundary;
        }
        node = Links(node).next;
    }
    NearestBoundaryArguments search{point,
        reinterpret_cast<float*>(const_cast<unsigned*>(&actualPointBits))};
    SceneryBoundary* nearest = Nearest(search);
    // 729C33 borrows this very incoming point cell as the score output.
    const unsigned score = actualPointBits;
    const unsigned limit = *reinterpret_cast<const volatile RawWord*>(NFS_AT(earlySharedFloat0p1));
    const float rounded = __builtin_bit_cast(float, score);
    return OrderedLess(CompareScore(static_cast<long double>(rounded), limit)) ? nearest : nullptr;
}

int VisibleSectionBoundaryQueries::Collect(volatile CollectBoundaryArguments& incoming) {
    auto* head = Hold(&ring_);
    auto* node = Links(head).next;
    int written = 0;
    if (node == head) return written;
    const unsigned outgoingCutoff = incoming.cutoffBits;
    do {
        auto* boundary = Hold(Boundary(node));
        const float* point = incoming.point;
        const long double score = ScoreBoundary(boundary, point, outgoingCutoff);
        if (OrderedLess(CompareScore(score, incoming.cutoffBits)) && written < incoming.capacity) {
            SceneryBoundary** output = incoming.output;
            output[written] = boundary;
            __asm__ volatile("" : : : "memory");
            ++written;
        }
        // The output is allowed to alias the ring or the remaining formals.
        node = Links(node).next;
    } while (node != head);
    return written;
}

__attribute__((noipa)) SceneryBoundary* VisibleSectionBoundaryQueries::NearestIncoming(
    SceneryBoundaryLinks* ring, volatile NearestBoundaryArguments* incoming) {
    return VisibleSectionBoundaryQueries(*ring).Nearest(*incoming);
}
__attribute__((noipa)) SceneryBoundary* VisibleSectionBoundaryQueries::FindIncoming(
    SceneryBoundaryLinks* ring, volatile unsigned* actualPointBits) {
    return VisibleSectionBoundaryQueries(*ring).Find(*actualPointBits);
}
__attribute__((noipa)) int VisibleSectionBoundaryQueries::CollectIncoming(
    SceneryBoundaryLinks* ring, volatile CollectBoundaryArguments* incoming) {
    return VisibleSectionBoundaryQueries(*ring).Collect(*incoming);
}

__attribute__((naked)) SceneryBoundary* NFS_THISCALL FindNearestVisibleSectionBoundary(
    SceneryBoundaryLinks*, const float*, float*) {
    __asm__ volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[run]\n\taddl $8,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret $8"
        : : [run] "i"(&VisibleSectionBoundaryQueries::NearestIncoming) : "memory");
}
__attribute__((naked)) SceneryBoundary* NFS_THISCALL FindVisibleSectionBoundary(
    SceneryBoundaryLinks*, const float*) {
    __asm__ volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[run]\n\taddl $8,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret $4"
        : : [run] "i"(&VisibleSectionBoundaryQueries::FindIncoming) : "memory");
}
__attribute__((naked)) int NFS_THISCALL CollectVisibleSectionBoundaries(
    SceneryBoundaryLinks*, SceneryBoundary**, int, const float*, float) {
    __asm__ volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[run]\n\taddl $8,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret $16"
        : : [run] "i"(&VisibleSectionBoundaryQueries::CollectIncoming) : "memory");
}
int NFS_THISCALL FindVisibleSectionNumber(SceneryBoundaryLinks* ring, const float* point) {
    auto* boundary = FindVisibleSectionBoundary(ring, point);
    return boundary ? reinterpret_cast<volatile SceneryBoundary*>(boundary)->section : 0;
}
} // namespace nfs::world

NFS_BIND_CODE(0x00729b20, nfs::world::FindNearestVisibleSectionBoundary);
NFS_DIAGNOSTIC_CODE(0x00729b20, nfs::world::FindNearestVisibleSectionBoundary);
NFS_BIND_CODE(0x00729bf0, nfs::world::FindVisibleSectionBoundary);
NFS_DIAGNOSTIC_CODE(0x00729bf0, nfs::world::FindVisibleSectionBoundary);
NFS_BIND_CODE(0x00729c90, nfs::world::CollectVisibleSectionBoundaries);
NFS_DIAGNOSTIC_CODE(0x00729c90, nfs::world::CollectVisibleSectionBoundaries);
NFS_BIND_CODE(0x007322c0, nfs::world::FindVisibleSectionNumber);
NFS_DIAGNOSTIC_CODE(0x007322c0, nfs::world::FindVisibleSectionNumber);
