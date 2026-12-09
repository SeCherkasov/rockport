#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/ai/navigation/wroadsegment.h"
#include "game/world/roads/road_profile_storage.h"
#include "game/world/roads/road_network_publication.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
using Word = unsigned __attribute__((may_alias));
}

unsigned WRoadSegment::UnpackDirection(const WRoadSegment* self,
                                      unsigned end, float* out) {
    // Both signed bytes are captured before the first output, including when
    // the output aliases the packed segment. Each multiplication rounds once.
    const int first = end != 0
        ? *static_cast<const volatile signed char*>(&self->field_12)
        : *static_cast<const volatile signed char*>(&self->field_15);
    const int second = end != 0
        ? *static_cast<const volatile signed char*>(&self->field_10)
        : *static_cast<const volatile signed char*>(&self->field_13);
    const unsigned firstScale = end != 0
        ? NFS_AT(roadDirectionReverseByteScale) : NFS_AT(earlySharedFloatOneOver127);
    const unsigned secondScale = end != 0
        ? NFS_AT(earlySharedFloatOneOver127) : NFS_AT(roadDirectionReverseByteScale);
    const volatile float x = static_cast<float>(static_cast<long double>(first)
        * *reinterpret_cast<const volatile float*>(firstScale));
    auto* const words = reinterpret_cast<volatile Word*>(out);
    words[0] = *reinterpret_cast<const volatile Word*>(&x);
    words[1] = 0;
    const volatile float z = static_cast<float>(static_cast<long double>(second)
        * *reinterpret_cast<const volatile float*>(secondScale));
    const unsigned result = *reinterpret_cast<const volatile Word*>(&z);
    words[2] = result;
    return result;
}

// The leaf providers share Direction's finite physical reply, while their
// public frame has only the output word. Direction removes its two words.
unsigned NFS_THISCALL WRoadSegment::DirectionForNonzeroEnd(const WRoadSegment*, float*) {
    asm volatile("pushl 4(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $1\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $4"
        :: [body] "i"(&WRoadSegment::Direction) : "memory");
}

unsigned NFS_THISCALL WRoadSegment::DirectionForZeroEnd(const WRoadSegment*, float*) {
    asm volatile("pushl 4(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $4"
        :: [body] "i"(&WRoadSegment::Direction) : "memory");
}

unsigned NFS_THISCALL WRoadSegment::Direction(
    const WRoadSegment*, unsigned, float*) {
    asm volatile("pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl 12(%%esp),%%esi\n\tpushl %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\tpushl 12(%%esp)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "leal 12(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "movl %%esi,%%edx\n\txorl %%ecx,%%ecx\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\tret $8"
        :: [body] "i"(&WRoadSegment::UnpackDirection) : "memory");
}

unsigned long long WRoadSegment::UnpackForward(const WRoadSegment* self,
    unsigned end, volatile unsigned* arguments) {
    const int first = end == 0
        ? *static_cast<const volatile signed char*>(&self->field_13)
        : *static_cast<const volatile signed char*>(&self->field_10);
    const int second = end == 0
        ? *static_cast<const volatile signed char*>(&self->field_15)
        : *static_cast<const volatile signed char*>(&self->field_12);
    arguments[0] = static_cast<unsigned>(first);
    auto* const out = reinterpret_cast<volatile Word*>(arguments[1]);
    arguments[0] = static_cast<unsigned>(second);
    const unsigned scale = end == 0
        ? NFS_AT(earlySharedFloatOneOver127) : NFS_AT(roadDirectionReverseByteScale);
    const volatile float x = static_cast<float>(static_cast<long double>(first)
        * *reinterpret_cast<const volatile float*>(scale));
    const unsigned xWord = *reinterpret_cast<const volatile Word*>(&x);
    out[0] = xWord;
    const volatile float z = static_cast<float>(static_cast<long double>(second)
        * *reinterpret_cast<const volatile float*>(scale));
    const unsigned zWord = *reinterpret_cast<const volatile Word*>(&z);
    out[1] = zWord;
    return (static_cast<unsigned long long>(zWord) << 32) | xWord;
}

float* NFS_THISCALL WRoadSegment::ForwardVector(const WRoadSegment*, unsigned,
                                               float*) {
    // The original also overwrites actual S4 with the two signed integers.
    // Keep the output pointer independently of output/argument aliasing.
    asm volatile("pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl 16(%%esp),%%esi\n\tmovl 12(%%esp),%%edi\n\t"
        "leal 12(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tpushl %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "leal 12(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "testl %%edi,%%edi\n\tjnz 1f\n\t"
        "movl %%edx,%%ecx\n\tmovl %%eax,%%edx\n\tjmp 2f\n\t"
        "1: movl %%eax,%%ecx\n\t2: movl %%esi,%%eax\n\t"
        "popl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\tret $8"
        :: [body] "i"(&WRoadSegment::UnpackForward) : "memory");
}

unsigned long long WRoadSegment::UnpackPair(volatile unsigned* arguments) {
    const auto* const self = reinterpret_cast<const WRoadSegment*>(arguments[0]);
    const int firstX = *static_cast<const volatile signed char*>(&self->field_12);
    const int firstZ = *static_cast<const volatile signed char*>(&self->field_10);
    arguments[0] = static_cast<unsigned>(firstX);
    auto* const first = reinterpret_cast<volatile Word*>(arguments[2]);
    arguments[0] = static_cast<unsigned>(firstZ);
    const volatile float x = static_cast<float>(static_cast<long double>(firstX)
        * *reinterpret_cast<const volatile float*>(NFS_AT(roadDirectionReverseByteScale)));
    first[0] = *reinterpret_cast<const volatile Word*>(&x);
    first[1] = 0;
    const volatile float z = static_cast<float>(static_cast<long double>(firstZ)
        * *reinterpret_cast<const volatile float*>(NFS_AT(earlySharedFloatOneOver127)));
    first[2] = *reinterpret_cast<const volatile Word*>(&z);

    // Reload the second pair only after the first triple has been published.
    const int secondX = *static_cast<const volatile signed char*>(&self->field_15);
    const int secondZ = *static_cast<const volatile signed char*>(&self->field_13);
    const unsigned secondWord = arguments[1];
    auto* const second = reinterpret_cast<volatile Word*>(secondWord);
    arguments[0] = static_cast<unsigned>(secondX);
    arguments[0] = static_cast<unsigned>(secondZ);
    const volatile float otherX = static_cast<float>(static_cast<long double>(secondX)
        * *reinterpret_cast<const volatile float*>(NFS_AT(earlySharedFloatOneOver127)));
    second[0] = *reinterpret_cast<const volatile Word*>(&otherX);
    second[1] = 0;
    const volatile float otherZ = static_cast<float>(static_cast<long double>(secondZ)
        * *reinterpret_cast<const volatile float*>(NFS_AT(roadDirectionReverseByteScale)));
    const unsigned reply = *reinterpret_cast<const volatile Word*>(&otherZ);
    second[2] = reply;
    return (static_cast<unsigned long long>(reply) << 32) | secondWord;
}

float* NFS_STDCALL WRoadSegment::DirectionPair(const WRoadSegment*, float*, float*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "leal 4(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "movl %%edx,%%ecx\n\txorl %%edx,%%edx\n\tret $12"
        :: [body] "i"(&WRoadSegment::UnpackPair) : "memory");
}

float* NFS_STDCALL WRoadSegment::DirectionPairByIndex(unsigned, float*, float*) {
    asm volatile("movl 4(%%esp),%%edx\n\timull $22,%%edx\n\t"
        "addl %[segments],%%edx\n\tmovl %%edx,4(%%esp)\n\t"
        "jmp %P[body]"
        :: [segments] "m"(::nfs::world::PublishedRoadNetwork().segments),
           [body] "i"(&WRoadSegment::DirectionPair) : "memory");
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00764850, nfs::ai::WRoadSegment::DirectionForNonzeroEnd);
NFS_DIAGNOSTIC_CODE(0x00764850, nfs::ai::WRoadSegment::DirectionForNonzeroEnd);
NFS_BIND_CODE(0x007648b0, nfs::ai::WRoadSegment::DirectionForZeroEnd);
NFS_DIAGNOSTIC_CODE(0x007648b0, nfs::ai::WRoadSegment::DirectionForZeroEnd);
NFS_BIND_CODE(0x00764aa0, nfs::ai::WRoadSegment::Direction);
NFS_DIAGNOSTIC_CODE(0x00764aa0, nfs::ai::WRoadSegment::Direction);
NFS_BIND_CODE(0x00764ad0, nfs::ai::WRoadSegment::ForwardVector);
NFS_DIAGNOSTIC_CODE(0x00764ad0, nfs::ai::WRoadSegment::ForwardVector);
NFS_BIND_CODE(0x00765510, nfs::ai::WRoadSegment::DirectionPair);
NFS_DIAGNOSTIC_CODE(0x00765510, nfs::ai::WRoadSegment::DirectionPair);
NFS_BIND_CODE(0x0076de20, nfs::ai::WRoadSegment::DirectionPairByIndex);
NFS_DIAGNOSTIC_CODE(0x0076de20, nfs::ai::WRoadSegment::DirectionPairByIndex);
