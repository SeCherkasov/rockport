#include "game/world/roads/road_segment_queries.h"
#include "game/world/roads/road_network_publication.h"
#include "game/math/legacy/rawmath.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {
namespace {
using Word = unsigned __attribute__((may_alias));
using Halfword = unsigned short __attribute__((may_alias));

float Float(unsigned word) { return __builtin_bit_cast(float, word); }
unsigned Read(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
long double Value(unsigned address) { return Float(Read(address)); }
unsigned RoundedWord(long double value) {
    unsigned word;
    asm volatile("fldt %[value]\n\tfstps %[word]"
        : [word] "=m"(word) : [value] "m"(value) : "st");
    return word;
}
void Normalize(volatile Word* vector) {
    auto* const storage = reinterpret_cast<float*>(const_cast<Word*>(vector));
    math::NormaliseIntoGated(storage, storage);
}
__attribute__((noipa, force_align_arg_pointer))
unsigned short Compare(long double left, long double right) {
    unsigned short status;
    asm volatile("fldt %[right]\n\tfldt %[left]\n\tfcompp\n\tfnstsw %%ax"
        : "=a"(status) : [left] "m"(left), [right] "m"(right)
        : "memory", "st", "st(1)");
    return status;
}
} // namespace

// Direction and offset keep their native entryESP-36 and entryESP-24 homes.
struct RoadSegmentQueries::LineProjection {
    unsigned eaxReply;
    unsigned reserved;
    Word direction[3];
    Word offset[3];
    Word roundedX;
    unsigned unused[2];
};

long double RoadSegmentQueries::ProjectLineArguments(volatile unsigned* arguments,
    LineProjection* projection) {
    static_assert(sizeof(LineProjection) == 44);
    static_assert(__builtin_offsetof(LineProjection, direction) == 8);
    static_assert(__builtin_offsetof(LineProjection, offset) == 20);
    const unsigned start = arguments[0];
    const unsigned end = arguments[1];
    volatile Word* const direction = projection->direction;
    volatile Word* const offset = projection->offset;
    direction[0] = RoundedWord(Value(end) - Value(start));
    direction[1] = RoundedWord(Value(end + 4u) - Value(start + 4u));
    direction[2] = RoundedWord(Value(end + 8u) - Value(start + 8u));
    Normalize(direction);

    const unsigned point = arguments[2];
    const long double x = Value(point) - Value(start);
    offset[0] = RoundedWord(x);
    const long double y = Value(point + 4u) - Value(start + 4u);
    offset[1] = RoundedWord(y);
    const long double z = Value(point + 8u) - Value(start + 8u);
    // Native S8 first holds rounded Z, then |offset|, then travel.
    arguments[1] = RoundedWord(z);
    offset[2] = RoundedWord(z);
    *static_cast<volatile Word*>(&projection->roundedX) = RoundedWord(x);
    const long double roundedZ = Float(arguments[1]);
    const long double roundedX = Float(
        *static_cast<const volatile Word*>(&projection->roundedX));
    const unsigned offsetSquare = RoundedWord(
        (roundedZ * roundedZ + y * y) + roundedX * roundedX);
    arguments[1] = RoundedWord(math::SquareRootRaw(Float(offsetSquare)));
    Normalize(offset);

    const long double dot =
        (static_cast<long double>(Float(offset[0])) * Float(direction[0]) +
         static_cast<long double>(Float(offset[2])) * Float(direction[2])) +
        static_cast<long double>(Float(offset[1])) * Float(direction[1]);
    arguments[1] = RoundedWord(dot * Float(arguments[1]));

    const long double backX = Value(start) - Value(end);
    const long double backY = Value(start + 4u) - Value(end + 4u);
    const long double backZ = Value(start + 8u) - Value(end + 8u);
    const unsigned spanSquare = RoundedWord(
        (backZ * backZ + backY * backY) + backX * backX);
    const long double span = math::SquareRootRaw(Float(spanSquare));
    const unsigned clamp = *reinterpret_cast<const volatile unsigned char*>(arguments + 4);
    // The original start-pointer cell is now its F32 span scratch.
    arguments[0] = RoundedWord(span);
    if (clamp != 0) {
        if ((Compare(Float(arguments[1]), Float(arguments[0])) & 0x100u) == 0) {
            const unsigned first = Read(end);
            const long double one = Value(NFS_AT(sharedUnitAndBaseInterface));
            const unsigned outputAddress = arguments[3];
            auto* const output = reinterpret_cast<volatile Word*>(outputAddress);
            output[0] = first;
            const unsigned second = Read(end + 4u);
            output[1] = second;
            output[2] = Read(end + 8u);
            projection->eaxReply = second;
            return one;
        }
        const unsigned status = Compare(Float(arguments[1]), Value(NFS_AT(sharedFloatZero)));
        const unsigned relation = status & 0x4100u;
        if (relation == 0x100u || relation == 0x4000u) {
            const unsigned first = Read(start);
            const long double zero = Value(NFS_AT(sharedFloatZero));
            const unsigned outputAddress = arguments[3];
            auto* const output = reinterpret_cast<volatile Word*>(outputAddress);
            output[0] = first;
            output[1] = Read(start + 4u);
            output[2] = Read(start + 8u);
            projection->eaxReply = outputAddress;
            return zero;
        }
    }

    // The repeated direction normalization is present at native 76E078.
    Normalize(direction);
    const long double stepX = static_cast<long double>(Float(direction[0])) * Float(arguments[1]);
    const unsigned outputAddress = arguments[3];
    const long double stepY = static_cast<long double>(Float(direction[1])) * Float(arguments[1]);
    direction[2] = RoundedWord(static_cast<long double>(Float(direction[2])) * Float(arguments[1]));
    auto* const output = reinterpret_cast<volatile Word*>(outputAddress);
    output[0] = RoundedWord(stepX + Value(start));
    output[1] = RoundedWord(stepY + Value(start + 4u));
    output[2] = RoundedWord(static_cast<long double>(Float(direction[2])) + Value(start + 8u));
    // Output can alias either original argument cell; both loads are late.
    const long double answer = static_cast<long double>(Float(arguments[1])) / Float(arguments[0]);
    projection->eaxReply = outputAddress;
    return answer;
}

long double NFS_STDCALL RoadSegmentQueries::ProjectLine(
    const float*, const float*, const float*, float*, unsigned) {
    asm volatile(
        "subl $44,%%esp\n\t.cfi_adjust_cfa_offset 44\n\t"
        "movl %%esp,%%edx\n\tleal 48(%%esp),%%eax\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[project]\n\t"
        "leal 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "movl (%%esp),%%eax\n\tleal 44(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -44\n\tret $20"
        : : [project] "i"(&ProjectLineArguments) : "memory");
}

// Two endpoint snapshots retain the native entryESP-24 and entryESP-12 homes.
struct RoadSegmentQueries::SegmentProjection {
    unsigned eaxReply;
    unsigned reserved;
    Word end[3];
    Word start[3];
};
long double RoadSegmentQueries::ProjectSegmentArguments(
    const volatile unsigned* arguments, SegmentProjection* projection) {
    static_assert(sizeof(SegmentProjection) == 32);
    static_assert(__builtin_offsetof(SegmentProjection, end) == 8);
    static_assert(__builtin_offsetof(SegmentProjection, start) == 20);
    const unsigned segment = arguments[0];
    const unsigned nodes = ::nfs::world::VolatileRoadNetwork().nodes;
    const unsigned firstIndex = *reinterpret_cast<const volatile Halfword*>(segment);
    const unsigned secondIndex = *reinterpret_cast<const volatile Halfword*>(segment + 2u);
    const unsigned end = nodes + (secondIndex << 5);
    const unsigned start = nodes + (firstIndex << 5);
    volatile Word* const to = projection->end;
    volatile Word* const from = projection->start;
    to[0] = Read(end);
    const unsigned endY = Read(end + 4u);
    const unsigned endZ = Read(end + 8u);
    const unsigned startX = Read(start);
    to[1] = endY;
    const unsigned clamp = arguments[3];
    const unsigned output = arguments[2];
    to[2] = endZ;
    const unsigned point = arguments[1];
    from[0] = startX;
    const unsigned startY = Read(start + 4u);
    const unsigned startZ = Read(start + 8u);
    from[1] = startY;
    from[2] = startZ;
    return ProjectWithReply(reinterpret_cast<const float*>(projection->start),
        reinterpret_cast<const float*>(projection->end),
        reinterpret_cast<const float*>(point), reinterpret_cast<float*>(output),
        clamp, &projection->eaxReply);
}

// Capture the full native integer reply separately from the wide ST0 result.
long double NFS_STDCALL RoadSegmentQueries::ProjectWithReply(
    const float*, const float*, const float*, float*, unsigned, unsigned*) {
    asm volatile(
        "pushl 20(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 20(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 20(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 20(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 20(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[project]\n\t.cfi_adjust_cfa_offset -20\n\t"
        "movl 24(%%esp),%%edx\n\tmovl %%eax,(%%edx)\n\tret $24"
        : : [project] "i"(&ProjectLine) : "memory");
}

long double NFS_STDCALL RoadSegmentQueries::ProjectSegment(
    const unsigned short*, const float*, float*, unsigned) {
    asm volatile(
        "subl $32,%%esp\n\t.cfi_adjust_cfa_offset 32\n\t"
        "movl %%esp,%%edx\n\tleal 36(%%esp),%%eax\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[project]\n\t"
        "leal 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "movl (%%esp),%%eax\n\tleal 32(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -32\n\tret $16"
        : : [project] "i"(&ProjectSegmentArguments) : "memory");
}
} // namespace nfs::world

NFS_BIND_CODE(0x0076df10, nfs::world::RoadSegmentQueries::ProjectLine);
NFS_DIAGNOSTIC_CODE(0x0076df10, nfs::world::RoadSegmentQueries::ProjectLine);
NFS_BIND_CODE(0x00774150, nfs::world::RoadSegmentQueries::ProjectSegment);
NFS_DIAGNOSTIC_CODE(0x00774150, nfs::world::RoadSegmentQueries::ProjectSegment);
