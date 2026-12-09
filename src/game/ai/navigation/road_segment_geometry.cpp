#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/ai/navigation/wroadsegment.h"
#include "game/world/roads/road_profile_storage.h"
#include "game/world/roads/road_network_publication.h"
#include "game/world/roads/road_lane_profile.h"
#include "game/math/legacy/rawmath.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::ai {
namespace {
using Word = unsigned __attribute__((may_alias));
}

unsigned WRoadSegment::NodeDelta(const WRoadSegment* self, float* delta,
    const volatile unsigned* arguments) {
    const unsigned startIndex =
        *static_cast<const volatile unsigned short*>(&self->nodeIndices[0]);
    const unsigned endIndex =
        *static_cast<const volatile unsigned short*>(&self->nodeIndices[1]);
    const unsigned nodes = ::nfs::world::VolatileRoadNetwork().nodes;
    const auto* const start = reinterpret_cast<const volatile float*>(
        nodes + startIndex * 32u);
    const auto* const end = reinterpret_cast<const volatile float*>(
        nodes + endIndex * 32u);
    const unsigned endY = *reinterpret_cast<const volatile Word*>(end + 1);
    const float endX = end[0];
    const unsigned endZ = *reinterpret_cast<const volatile Word*>(end + 2);
    const long double x = static_cast<long double>(endX) - start[0];
    const long double y = static_cast<long double>(__builtin_bit_cast(float, endY)) - start[1];
    const long double z = static_cast<long double>(__builtin_bit_cast(float, endZ)) - start[2];
    // 76DDDE/76DDEC/76DDFA round Z, X, Y before normalization.
    const volatile float roundedZ = static_cast<float>(z);
    const volatile float roundedX = static_cast<float>(x);
    const unsigned output = arguments[1];
    const volatile float roundedY = static_cast<float>(y);
    auto* const words = reinterpret_cast<volatile Word*>(delta);
    words[0] = *reinterpret_cast<const volatile Word*>(&roundedX);
    words[1] = *reinterpret_cast<const volatile Word*>(&roundedY);
    words[2] = *reinterpret_cast<const volatile Word*>(&roundedZ);
    return output;
}

// STD2/RET8. Keep the original late S8 read and all replies of Normalise.
float* NFS_STDCALL WRoadSegment::ForwardDirection(const WRoadSegment*, float*) {
    asm volatile(
        "subl $24,%%esp\n\t.cfi_adjust_cfa_offset 24\n\t"
        "leal 28(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tleal 16(%%esp),%%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl 36(%%esp)\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[delta]\n\t"
        "leal 12(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "leal 16(%%esp),%%ecx\n\tpushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[normalize]\n\t"
        "leal 32(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -32\n\tret $8"
        :: [delta] "i"(&WRoadSegment::NodeDelta),
           [normalize] "i"(&math::NormaliseIntoGated) : "memory");
}

unsigned long long WRoadSegment::UnpackStartControl(const WRoadSegment* self,
    const volatile unsigned* arguments, unsigned* output) {
    const unsigned magnitude =
        *static_cast<const volatile unsigned short*>(&self->field_e);
    const int x = *static_cast<const volatile signed char*>(&self->field_13);
    const int y = *static_cast<const volatile signed char*>(&self->field_14);
    const int z = *static_cast<const volatile signed char*>(&self->field_15);
    const long double scaledMagnitude = static_cast<long double>(magnitude) *
        *reinterpret_cast<const volatile float*>(NFS_AT(data_008EB344));
    const unsigned outWord = arguments[0];
    const long double scale = scaledMagnitude *
        *reinterpret_cast<const volatile float*>(NFS_AT(earlySharedFloatOneOver127));
    *output = outWord;
    auto* const out = reinterpret_cast<volatile Word*>(outWord);
    const volatile float first = static_cast<float>(static_cast<long double>(x) * scale);
    out[0] = *reinterpret_cast<const volatile Word*>(&first);
    const volatile float second = static_cast<float>(static_cast<long double>(y) * scale);
    const unsigned secondWord = *reinterpret_cast<const volatile Word*>(&second);
    out[1] = secondWord;
    const volatile float third = static_cast<float>(static_cast<long double>(z) * scale);
    const unsigned thirdWord = *reinterpret_cast<const volatile Word*>(&third);
    out[2] = thirdWord;
    return (static_cast<unsigned long long>(secondWord) << 32) | thirdWord;
}

// THIS1/RET4, EAX=raw Z, ECX=raw Y, EDX=the held output pointer.
void NFS_THISCALL WRoadSegment::StartControl(const WRoadSegment*, float*) {
    asm volatile(
        "subl $4,%%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "leal 8(%%esp),%%eax\n\tmovl %%esp,%%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "leal 12(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "movl %%edx,%%ecx\n\tmovl (%%esp),%%edx\n\t"
        "leal 4(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
        :: [body] "i"(&WRoadSegment::UnpackStartControl) : "memory");
}

// The native leaf preserves ECX/EDX, including an end byte held in DL.
unsigned NFS_THISCALL WRoadSegment::IsProfileReversed(const WRoadSegment*, unsigned) {
    asm volatile(
        "cmpl $0,4(%%esp)\n\tmovzwl 10(%%ecx),%%eax\n\tjne 1f\n\t"
        "shrl $10,%%eax\n\tandl $1,%%eax\n\tret $4\n\t"
        "1: shrl $9,%%eax\n\tandl $1,%%eax\n\tret $4"
        ::: "memory");
}

unsigned long long WRoadSegment::LookupProfile(const WRoadSegment* self, unsigned end) {
    const unsigned code = *reinterpret_cast<const volatile unsigned short*>(
        reinterpret_cast<unsigned>(self) + end * 2u);
    const unsigned nodes = ::nfs::world::VolatileRoadNetwork().nodes;
    const unsigned node = nodes + code * 32u;
    unsigned table = nodes;
    unsigned result = NFS_AT(defaultRoadLaneProfile);
    if (node != 0) {
        const short slot = *reinterpret_cast<const volatile short*>(node + 0xe);
        if (slot >= 0) {
            table = ::nfs::world::VolatileRoadNetwork().profiles;
            result = table + static_cast<unsigned>(slot) * 64u;
        }
    }
    return (static_cast<unsigned long long>(table) << 32) | result;
}

world::RoadLaneProfile* NFS_STDCALL WRoadSegment::ProfileForEnd(
    const WRoadSegment*, unsigned) {
    asm volatile(
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "leal 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "movl %%edx,%%ecx\n\tpopl %%edx\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret $8"
        :: [body] "i"(&WRoadSegment::LookupProfile) : "memory");
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x0076dda0, nfs::ai::WRoadSegment::ForwardDirection);
NFS_DIAGNOSTIC_CODE(0x0076dda0, nfs::ai::WRoadSegment::ForwardDirection);
NFS_BIND_CODE(0x00404390, nfs::ai::WRoadSegment::StartControl);
NFS_DIAGNOSTIC_CODE(0x00404390, nfs::ai::WRoadSegment::StartControl);
NFS_BIND_CODE(0x007647b0, nfs::ai::WRoadSegment::IsProfileReversed);
NFS_DIAGNOSTIC_CODE(0x007647b0, nfs::ai::WRoadSegment::IsProfileReversed);
NFS_BIND_CODE(0x00765410, nfs::ai::WRoadSegment::ProfileForEnd);
NFS_DIAGNOSTIC_CODE(0x00765410, nfs::ai::WRoadSegment::ProfileForEnd);
