#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/ai/navigation/wroadsegment.h"
#include "game/world/roads/road_network_publication.h"
#include "game/world/roads/roadspline.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math { void NormalisePlanar(float*, const float*); }

namespace nfs::ai {
namespace {
using Word = unsigned __attribute__((may_alias));
float Float(unsigned word) { return __builtin_bit_cast(float, word); }
unsigned RoundedWord(long double value) {
    unsigned word;
    asm volatile("fldt %[value]\n\tfstps %[word]"
        : [word] "=m"(word) : [value] "m"(value) : "st");
    return word;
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

// Native local vector addresses matter to the full EAX/ECX/EDX replies.
struct WRoadSegment::EndOffset {
    unsigned eaxReply;
    unsigned entryStatus;
    Word normal[2];
    Word direction[2];
    Word farNode[2];
    Word nearNode[2];
    Word nearControl[3];
    Word farControl[3];
};
long double WRoadSegment::MeasureEndOffset(const volatile unsigned* arguments,
    EndOffset* offset) {
    static_assert(sizeof(EndOffset) == 64);
    static_assert(__builtin_offsetof(EndOffset, normal) == 8);
    static_assert(__builtin_offsetof(EndOffset, direction) == 16);
    static_assert(__builtin_offsetof(EndOffset, nearControl) == 40);
    static_assert(__builtin_offsetof(EndOffset, farControl) == 52);
    const unsigned segments = ::nfs::world::VolatileRoadNetwork().segments;
    const unsigned nodes = ::nfs::world::VolatileRoadNetwork().nodes;
    const unsigned index = arguments[0];
    const auto* const segment = reinterpret_cast<const WRoadSegment*>(segments + index * 0x16u);
    const unsigned first = *static_cast<const volatile unsigned short*>(&segment->nodeIndices[0]);
    offset->direction[0] = nodes + first * 32u;
    const unsigned second = *static_cast<const volatile unsigned short*>(&segment->nodeIndices[1]);
    const unsigned end = arguments[1];
    offset->direction[1] = nodes + second * 32u;
    const unsigned nodeWords = reinterpret_cast<unsigned>(offset->direction);
    const auto* const nearNode = reinterpret_cast<const volatile Word*>(
        *reinterpret_cast<const volatile Word*>(nodeWords + end * 4u));
    const auto* const farNode = reinterpret_cast<const volatile Word*>(
        *reinterpret_cast<const volatile Word*>(nodeWords + (end ^ 1u) * 4u));
    if (end == 1) {
        StartControl(segment, reinterpret_cast<float*>(offset->farControl));
    } else {
        math::UnpackScaledDirection(segment, reinterpret_cast<float*>(offset->farControl));
    }
    if (end == 0) {
        StartControl(segment, reinterpret_cast<float*>(offset->nearControl));
    } else {
        math::UnpackScaledDirection(segment, reinterpret_cast<float*>(offset->nearControl));
    }

    const unsigned farX = farNode[0];
    const long double normalX = -static_cast<long double>(Float(offset->nearControl[0]));
    const unsigned farZ = farNode[2];
    const unsigned nearX = nearNode[0];
    offset->farNode[0] = farX;
    const unsigned nearZ = nearNode[2];
    offset->normal[0] = RoundedWord(normalX);
    const long double normalZ = -static_cast<long double>(Float(offset->nearControl[2]));
    offset->farNode[1] = farZ;
    offset->normal[1] = RoundedWord(normalZ);
    offset->nearNode[0] = nearX;
    const long double directionX = static_cast<long double>(Float(offset->normal[0])) +
        Float(offset->farControl[0]);
    offset->nearNode[1] = nearZ;
    offset->direction[0] = RoundedWord(directionX);
    offset->direction[1] = RoundedWord(static_cast<long double>(Float(offset->normal[1])) +
        Float(offset->farControl[2]));
    math::NormalisePlanar(reinterpret_cast<float*>(offset->direction),
                          reinterpret_cast<const float*>(offset->direction));
    math::NormalisePlanar(reinterpret_cast<float*>(offset->normal),
                          reinterpret_cast<const float*>(offset->normal));

    const long double a = static_cast<long double>(Float(offset->farNode[0])) - Float(offset->nearNode[0]);
    const long double b = static_cast<long double>(Float(offset->farNode[1])) - Float(offset->nearNode[1]);
    long double dot = static_cast<long double>(Float(offset->direction[1])) * Float(offset->normal[1]) +
        static_cast<long double>(Float(offset->direction[0])) * Float(offset->normal[0]);
    const long double floor = *reinterpret_cast<const volatile float*>(NFS_AT(earlySharedFloat0p1));
    const unsigned short status = Compare(floor, dot);
    const unsigned top = ((offset->entryStatus >> 11) - 3u) & 7u;
    // 45F3C0 leaves EAX=destination on both arms; 765ACE changes AX only.
    offset->eaxReply = (reinterpret_cast<unsigned>(offset->normal) & 0xffff0000u) |
        (status & 0xc7ffu) | (top << 11);
    if ((status & 0x4100u) == 0) {
        dot = *reinterpret_cast<const volatile float*>(NFS_AT(earlySharedFloat0p1));
    }
    const long double cross = static_cast<long double>(Float(offset->normal[1])) * a -
        b * Float(offset->normal[0]);
    const long double turn =
        (static_cast<long double>(Float(offset->normal[1])) * Float(offset->direction[0]) -
         static_cast<long double>(Float(offset->direction[1])) * Float(offset->normal[0])) / dot;
    const long double along = b * Float(offset->normal[1]) + a * Float(offset->normal[0]);
    return cross - turn * along;
}

long double NFS_STDCALL WRoadSegment::MeasureEndOffsetByIndex(int, int) {
    asm volatile(
        "subl $64,%%esp\n\t.cfi_adjust_cfa_offset 64\n\t"
        "fnstsw %%ax\n\tmovzwl %%ax,%%eax\n\tmovl %%eax,4(%%esp)\n\t"
        "movl %%esp,%%edx\n\tleal 68(%%esp),%%eax\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[measure]\n\t"
        "leal 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "leal 8(%%esp),%%ecx\n\tmovl %%ecx,%%edx\n\tmovl (%%esp),%%eax\n\t"
        "leal 64(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -64\n\tret $8"
        :: [measure] "i"(&WRoadSegment::MeasureEndOffset) : "memory");
}
} // namespace nfs::ai

NFS_BIND_CODE(0x007659c0, nfs::ai::WRoadSegment::MeasureEndOffsetByIndex);
NFS_DIAGNOSTIC_CODE(0x007659c0, nfs::ai::WRoadSegment::MeasureEndOffsetByIndex);
