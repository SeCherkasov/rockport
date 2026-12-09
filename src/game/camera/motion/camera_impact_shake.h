#pragma once
#include "game/math/curves/impulse_shaker.h"

namespace nfs::camera {
using CameraImpactShakeSlot = math::tShaker;
inline constexpr unsigned kImpactShakeSlotCount = 2;

namespace detail {
inline constexpr unsigned kOriginalImpactShakeSlots = 0x00925aa0u;
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
#if defined(__x86_64__)
alignas(32) inline CameraImpactShakeSlot impactShakeSlots[kImpactShakeSlotCount]{};
#else
alignas(32) extern CameraImpactShakeSlot impactShakeSlots[kImpactShakeSlotCount];
#endif
inline constexpr auto kImpactShakeSlotsOperand = impactShakeSlots;
#else
inline constexpr auto kImpactShakeSlotsOperand = kOriginalImpactShakeSlots;
#endif
}  // namespace detail

// These records borrow the two original cdecl argument cells, including reads
// performed after the speed and shaker callbacks. They are not parameter copies.
struct __attribute__((may_alias)) CameraImpactShakeTarget {
    volatile int kind;
    void* volatile basis;
};
struct __attribute__((may_alias)) CameraImpactShakeRequest {
    volatile unsigned slotIndex;
    const float* volatile impact;
};
class CameraImpactShakeBank {
public:
    static CameraImpactShakeSlot& At(unsigned index) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return detail::impactShakeSlots[index];
#else
        // Comparison entries address the mapped stock image, including synthetic indices.
        const unsigned address = detail::kOriginalImpactShakeSlots + (index << 5);
        return *reinterpret_cast<CameraImpactShakeSlot*>(address);
#endif
    }
    static CameraImpactShakeSlot* ForCameraKind(int kind);
    static void ApplyToBasis(CameraImpactShakeTarget& actual);
    static void SubmitImpact(CameraImpactShakeRequest& actual);
};
#if !defined(__x86_64__)
static_assert(sizeof(CameraImpactShakeSlot) == 0x20);
static_assert(__builtin_offsetof(CameraImpactShakeSlot, envelope) == 0x10);
static_assert(__builtin_offsetof(CameraImpactShakeSlot, phase) == 0x14);
static_assert(__builtin_offsetof(CameraImpactShakeSlot, periodBits) == 0x18);
static_assert(__builtin_offsetof(CameraImpactShakeSlot, gateScaleBits) == 0x1c);
static_assert(sizeof(CameraImpactShakeTarget) == 8);
static_assert(sizeof(CameraImpactShakeRequest) == 8);
#endif

__attribute__((naked, noipa))
void ApplyCameraImpactShake(int kind, void* basis);
__attribute__((naked, noipa))
void SubmitCameraImpactShake(int index, const float* impact);
}  // namespace nfs::camera
