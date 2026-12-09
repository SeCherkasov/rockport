#include "game/world/roads/road_segment_queries.h"
#include "game/world/roads/road_network_publication.h"
#include "game/world/roads/road_segment_profiles.h"
#include "game/world/roads/roadspline.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
namespace {
using RawWord = unsigned __attribute__((may_alias));
using RawHalf = unsigned short __attribute__((may_alias));
unsigned Word(unsigned address) { return *reinterpret_cast<const volatile RawWord*>(address); }
unsigned Half(unsigned address) { return *reinterpret_cast<const volatile RawHalf*>(address); }
unsigned char Byte(unsigned address) { return *reinterpret_cast<const volatile unsigned char*>(address); }
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
} // namespace

void RoadSegmentQueries::ClampAmount(volatile ArgumentWord& amount) {
    // Both compares read the actual amount cell; unordered values stay raw.
    asm volatile(
        "flds %[amount]\n\tfcomps %[one]\n\tfnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\tjnz 1f\n\t"
        "movl $0x3f800000, %[amount]\n\tjmp 3f\n"
        "1:\n\tflds %[amount]\n\tfcomps %[zero]\n\tfnstsw %%ax\n\t"
        "testb $5, %%ah\n\tjp 3f\n\tmovl $0, %[amount]\n"
        "3:"
        : [amount] "+m"(amount)
        : [one] "m"(Global<float>(NFS_AT(sharedUnitAndBaseInterface))),
          [zero] "m"(Global<float>(NFS_AT(sharedFloatZero)))
        : "eax", "cc", "memory", "st");
}

void RoadSegmentQueries::InterpolateStraight(const PositionWords& start,
    const PositionWords& end, const volatile ArgumentWord& amount, float* output) {
    // Publish each F32 before reading the next amount/input: output can alias
    // either endpoint or the original amount cell.
    asm volatile(
        "flds 0(%[end])\n\tfsubs 0(%[start])\n\tfmuls (%[amount])\n\t"
        "fadds 0(%[start])\n\tfstps 0(%[output])\n\t"
        "flds 4(%[end])\n\tfsubs 4(%[start])\n\tfmuls (%[amount])\n\t"
        "fadds 4(%[start])\n\tfstps 4(%[output])\n\t"
        "flds 8(%[end])\n\tfsubs 8(%[start])\n\tfmuls (%[amount])\n\t"
        "fadds 8(%[start])\n\tfstps 8(%[output])"
        : : [start] "S"(&start), [end] "D"(&end),
            [amount] "c"(&amount), [output] "b"(output)
        : "memory", "st");
}

__attribute__((naked)) float* NFS_STDCALL RoadSegmentQueries::CurveRaw(
    const float*, const float*, void*, unsigned, float*) {
    // This call-created packet has the accepted curve's exact five words.
    // Tail forwarding avoids an eager float load/store of amountBits.
    asm volatile("jmp %P[curve]" : : [curve] "i"(&EvaluateSegmentCurve_76e0d0));
}

__attribute__((noipa)) int NFS_STDCALL
RoadSegmentQueries::PointArguments(volatile ArgumentWord* words) {
    ClampAmount(words[1]);
    const unsigned segment = words[0];
    const unsigned firstId = Half(segment);
    const unsigned nodes = ::nfs::world::VolatileRoadNetwork().nodes;
    const unsigned secondId = Half(segment + 2u);
    const unsigned first = nodes + (firstId << 5);
    const unsigned second = nodes + (secondId << 5);
    const bool curved = (Byte(segment + 0xbu) & 1u) != 0;
    PositionWords start, end;
    for (unsigned i = 0; i != 3; ++i) start.xyz[i] = Word(first + i * 4u);
    for (unsigned i = 0; i != 3; ++i) end.xyz[i] = Word(second + i * 4u);
    auto* const output = reinterpret_cast<float*>(words[2]);
    if (curved) {
        return reinterpret_cast<int>(CurveRaw(
            reinterpret_cast<const float*>(&start), reinterpret_cast<const float*>(&end),
            reinterpret_cast<void*>(segment), words[1], output));
    }
    InterpolateStraight(start, end, words[1], output);
    return reinterpret_cast<int>(output);
}

__attribute__((noipa)) float* NFS_STDCALL
RoadSegmentQueries::EndpointsArguments(volatile ArgumentWord* words) {
    const unsigned startAddress = words[0];
    const auto* const start = reinterpret_cast<const PositionWords*>(startAddress);
    const auto* const end = reinterpret_cast<const PositionWords*>(words[1]);
    auto* const output = reinterpret_cast<float*>(words[4]);
    InterpolateStraight(*start, *end, words[3], output);
    // The straight native entry leaves start in EAX; curve leaves its reply.
    return reinterpret_cast<float*>(startAddress);
}

__attribute__((noipa)) int NFS_STDCALL
RoadSegmentQueries::LaneArguments(const volatile ArgumentWord* words) {
    RoadLaneProfile* ends[2];
    RoadSegmentProfiles::Resolve(reinterpret_cast<const void*>(words[0]), ends);
    const unsigned profile = reinterpret_cast<unsigned>(ends[0]);
    const int count = Byte(profile);
    int wanted = __builtin_bit_cast(int, words[1]);
    for (int index = 0; index < count; ++index) {
        if ((Word(profile + 4u + static_cast<unsigned>(index) * 4u) & 0xfu) == 1u) {
            if (wanted <= 0) return index;
            --wanted;
        }
    }
    return 0;
}

__attribute__((naked)) int NFS_STDCALL
RoadSegmentQueries::PointOnSegment(void*, float, float*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[body]\n\t"
        "leave\n\t.cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret $12"
        : : [body] "i"(&PointArguments));
}
__attribute__((naked)) float* NFS_STDCALL
RoadSegmentQueries::InterpolateEndpoints(const float*, const float*, void*, unsigned, float*) {
    asm volatile(
        "movl 12(%%esp),%%eax\n\ttestb $1,11(%%eax)\n\tjnz 1f\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[body]\n\t"
        "leave\n\t.cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret $20\n"
        "1:\n\tjmp %P[curve]"
        : : [body] "i"(&EndpointsArguments), [curve] "i"(&EvaluateSegmentCurve_76e0d0));
}
__attribute__((naked)) int NFS_STDCALL
RoadSegmentQueries::TrafficLaneIndex(const void*, int) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[body]\n\t"
        "leave\n\t.cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret $8"
        : : [body] "i"(&LaneArguments));
}
} // namespace nfs::world
NFS_BIND_CODE(0x0077b720, nfs::world::RoadSegmentQueries::PointOnSegment);
NFS_DIAGNOSTIC_CODE(0x0077b720, nfs::world::RoadSegmentQueries::PointOnSegment);
NFS_BIND_CODE(0x00773fd0, nfs::world::RoadSegmentQueries::InterpolateEndpoints);
NFS_DIAGNOSTIC_CODE(0x00773fd0, nfs::world::RoadSegmentQueries::InterpolateEndpoints);
NFS_BIND_CODE(0x0076dcd0, nfs::world::RoadSegmentQueries::TrafficLaneIndex);
NFS_DIAGNOSTIC_CODE(0x0076dcd0, nfs::world::RoadSegmentQueries::TrafficLaneIndex);
