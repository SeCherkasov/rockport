#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/hook.h"
#include "game/world/roads/road_profile_storage.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {

namespace {

// Keep FILD/m32 FMUL/FSTP and copy the rounded word without a float reload.
template <auto Scale>
unsigned ScaledByteWord(int value) {
    unsigned rounded;
    asm volatile(
        "fildl %[value]\n\t"
        "fmuls %[scale]\n\t"
        "fstps %[rounded]"
        : [rounded] "=m"(rounded)
        : [value] "m"(value),
          [scale] "m"(*reinterpret_cast<const float*>(Scale.Address()))
        : "memory", "st");
    return rounded;
}

}  // namespace

// Snapshot the signed bytes before output writes, including overlapping output.
template <unsigned A, unsigned B, auto Scale>
void NFS_THISCALL ExpandTwoBytes(void* self, float* result) {
    const auto* const bytes = static_cast<const signed char*>(self);
    const int first = bytes[A];
    const int second = bytes[B];
    auto* const words = reinterpret_cast<unsigned*>(result);
    words[0] = ScaledByteWord<Scale>(first);
    words[1] = ScaledByteWord<Scale>(second);
}

template <unsigned Offset, auto Scale>
void NFS_THISCALL ExpandThreeBytes(void* self, float* result) {
    const auto* const bytes = static_cast<const signed char*>(self);
    const int first = bytes[Offset];
    const int second = bytes[Offset + 1];
    const int third = bytes[Offset + 2];
    auto* const words = reinterpret_cast<unsigned*>(result);
    words[0] = ScaledByteWord<Scale>(first);
    words[1] = ScaledByteWord<Scale>(second);
    words[2] = ScaledByteWord<Scale>(third);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00764910, nfs::ai::ExpandTwoBytes<0x10u, 0x12u, NFS_COPY_LOCATION(roadDirectionReverseByteScale)>);
NFS_DIAGNOSTIC_CODE(0x00764910, nfs::ai::ExpandTwoBytes<0x10u, 0x12u, NFS_COPY_LOCATION(roadDirectionReverseByteScale)>);
NFS_BIND_CODE(0x007649c0, nfs::ai::ExpandTwoBytes<0x13u, 0x15u, NFS_COPY_LOCATION(earlySharedFloatOneOver127)>);
NFS_DIAGNOSTIC_CODE(0x007649c0, nfs::ai::ExpandTwoBytes<0x13u, 0x15u, NFS_COPY_LOCATION(earlySharedFloatOneOver127)>);
NFS_BIND_CODE(0x00764a10, nfs::ai::ExpandThreeBytes<0x13u, NFS_COPY_LOCATION(earlySharedFloatOneOver127)>);
NFS_DIAGNOSTIC_CODE(0x00764a10, nfs::ai::ExpandThreeBytes<0x13u, NFS_COPY_LOCATION(earlySharedFloatOneOver127)>);
NFS_BIND_CODE(0x00764960, nfs::ai::ExpandThreeBytes<0x10u, NFS_COPY_LOCATION(roadDirectionReverseByteScale)>);
NFS_DIAGNOSTIC_CODE(0x00764960, nfs::ai::ExpandThreeBytes<0x10u, NFS_COPY_LOCATION(roadDirectionReverseByteScale)>);
