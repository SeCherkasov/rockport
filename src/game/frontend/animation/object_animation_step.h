#pragma once
#include "core/original.h"

namespace nfs::frontend {
// Borrowed numeric state of kind-4 FE objects. Runtime pointers retain the
// process width; the serialized package layout is not a native object layout.
struct ObjectAnimationState {
    volatile unsigned& flags;
    volatile float& across;
    volatile float& down;
    const volatile float& axisAcross;
    const volatile float& axisDown;
    void* const volatile& acrossTrack;
    void* const volatile& downTrack;
    const volatile float& targetAcross;
    const volatile float& targetDown;
    const volatile float& directionAcross;
    const volatile float& directionDown;
    volatile float& pulse;
    volatile float& pulseRate;
};
unsigned ResetObjectAnimation(ObjectAnimationState& state);
void AdvanceObjectAnimation(ObjectAnimationState& state, float elapsed);
// The kind-4 dispatch of FEPackage::AdvanceObjectBorrowed: FILD32/FST32 before
// the animation step. The incoming packet cell is read at dispatch time.
void AdvanceObjectAnimationTicks(ObjectAnimationState& state, const volatile int& elapsed);
#if defined(__i386__)
void AdvanceObjectAnimationTicks(void* object, const volatile int& elapsed);
void NFS_THISCALL Advance_5b6550(void* object, float elapsed);
unsigned NFS_THISCALL ClearFlags_5afa10(void* object);
#endif
} // namespace nfs::frontend
