#pragma once
#include "core/original.h"

namespace nfs::camera {
// The two banks share channel order: translation X/Y, then two angles.
struct CameraShakeBank {
    volatile float rates[4];
    volatile float amplitudes[4];
};
struct CameraShakeRig {
    unsigned char unk_00[0x70];
    CameraShakeBank first;
    CameraShakeBank second;
    unsigned char unk_B0[0x14];
    float angularSpan;
#if defined(__x86_64__)
    void* Apply(float* const volatile& matrix, const volatile float& phase,
                const volatile float& spread);
    // Native callers borrow the original projection reference explicitly.
    void* ApplyWithAngularLimit(float* const volatile& matrix,const volatile float& phase,
                const volatile float& spread,const volatile unsigned short& limit);
#else

    // The original matrix/phase/spread words remain borrowed across callbacks.
    void* Apply(volatile unsigned* actualWords);
#endif
};
#if defined(__x86_64__)
// The shared camera angular limit is external live owner state.
void SetCameraShakeAngularLimit(const volatile unsigned short& limit);
struct CameraShakeClocks {
    const volatile unsigned& world;
    const volatile unsigned& wall;
};
void SetCameraShakeClocks(CameraShakeClocks& clocks);
#endif
// Borrowed controller prefix, also used by the accepted cubic mover.
// This view does not declare a complete mover or an inheritance relation.
struct __attribute__((may_alias)) CameraShakeController {
    void* table;
    unsigned char unk_04[0x18];
    CameraShakeRig* volatile rig;

    // Original words: matrix, source, first amplitude scale, second scale.
    void Prepare(volatile unsigned* actualWords);

    // 468870: native ECX plus matrix/scale/clock words; only the low clock byte is used.
    static void __attribute__((force_align_arg_pointer)) NFS_THISCALL SubmitScaled(
        CameraShakeController* self, void* matrix, float scale,
        unsigned char clock);

    // 470A60: native ECX plus target/amount/alternate, RET 0C.
    static void __attribute__((force_align_arg_pointer)) NFS_THISCALL SubmitRadial(
        CameraShakeController* self, void* target, float amount, bool alternate);

private:
    struct RadialRequest;
    void PublishDefaultRates();
    void PublishScaledAmplitudes(float scale);
};
static_assert(sizeof(CameraShakeBank) == 0x20);
static_assert(__builtin_offsetof(CameraShakeRig, first) == 0x70);
static_assert(__builtin_offsetof(CameraShakeRig, second) == 0x90);
static_assert(__builtin_offsetof(CameraShakeRig, angularSpan) == 0xC4);
#if defined(__i386__)
static_assert(__builtin_offsetof(CameraShakeController, rig) == 0x1C);
#endif

#if defined(__i386__)
__attribute__((naked, noipa, optimize("no-optimize-sibling-calls")))
#endif
void* NFS_THISCALL ApplyCameraShakeRig(CameraShakeRig* self, void* matrix,
                                      float phase, float spread);
__attribute__((naked, noipa, optimize("no-optimize-sibling-calls")))
void NFS_THISCALL PrepareCameraShakeRig(CameraShakeController* self, void* matrix,
                                       void* source, unsigned firstScaleBits,
                                       unsigned secondScaleBits);
}  // namespace nfs::camera
