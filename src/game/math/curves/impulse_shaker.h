#include "game/math/calculation.h"
#pragma once
#include "core/original.h"
#include "game/math/legacy/tenvelope.h"

namespace nfs::math {
struct __attribute__((may_alias)) ShakerArmArguments {
    const float* volatile direction;
    volatile unsigned periodBits;
    volatile unsigned gateScaleBits;
};
struct tShaker {
    volatile float direction[3];
    unsigned unk_0C;
    tEnvelope* volatile envelope;
    volatile float phase;
    volatile unsigned periodBits;
    volatile unsigned gateScaleBits;

    // Low word is held output, high word is pre-publication raw Z for ECX.
    unsigned long long Sample(float* volatile& actualOutput);
    // The timing words also retain the native residual EDX:EAX pair.
    unsigned long long Arm(ShakerArmArguments& actual);
};
#if !defined(__x86_64__)
static_assert(sizeof(tShaker) == 0x20);
static_assert(__builtin_offsetof(tShaker, envelope) == 0x10);
static_assert(__builtin_offsetof(tShaker, phase) == 0x14);
static_assert(__builtin_offsetof(tShaker, periodBits) == 0x18);
static_assert(__builtin_offsetof(tShaker, gateScaleBits) == 0x1C);
static_assert(sizeof(ShakerArmArguments) == 12);
#else
static_assert(sizeof(tShaker) == 0x28);
static_assert(__builtin_offsetof(tShaker, envelope) == 0x10);
static_assert(__builtin_offsetof(tShaker, phase) == 0x18);
static_assert(__builtin_offsetof(tShaker, periodBits) == 0x1c);
static_assert(sizeof(ShakerArmArguments) == 0x10);
#endif

// Existing provider names retain their proved ABI for accepted consumers.
#if defined(__i386__)
__attribute__((naked, noipa))
#endif
::nfs::math::Calculation NFS_THISCALL tEnvelope_GetValue(void* self, float value);
#if defined(__i386__)
__attribute__((naked, noipa))
#endif
float* NFS_THISCALL tShaker_GetValue(void* self, float* output);
#if defined(__i386__)
__attribute__((naked, noipa))
#endif
void NFS_THISCALL StoreNegatedTriple(void* self, const float* direction,
                                    unsigned periodBits, unsigned gateScaleBits);
}  // namespace nfs::math
