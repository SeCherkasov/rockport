#pragma once
#include "core/original.h"
#include <cstddef>

namespace nfs::camera {

// Scratch ownership for re-aiming an existing camera transform. The eye and
// target pointers are held through the math calls; the offset stays borrowed
// until the target has been projected into the first frame.
class CameraAimFrame final {
public:
    CameraAimFrame(float* matrix, const float* eye, const float* target);
    void Reaim(const float* volatile& offset);
    // Rotate unit forward around the normalized target-origin axis. The
    // native entry borrows all four original words through both math calls.
    static void* TurnForward(float* output, const float* origin,
                             const float* target, unsigned angle);
    static void* TurnForwardEntry(float*, const float*, const float*, unsigned)
#if defined(__i386__)
        __attribute__((naked, noipa));
#else
        ;
#endif

private:
    static void* TurnForwardIncoming(const volatile unsigned* arguments)
        __attribute__((noipa, force_align_arg_pointer));
    void CaptureUp();
    void BuildFrames();
    void ProjectTarget();
    void ApplyPlanarOffset(const float* offset);
    void PublishAim();

    float* const matrix_;
    const float* const eye_;
    const float* const target_;
    alignas(16) float up_[4];
    alignas(16) float frame_[16];
    alignas(16) float inverse_[16];
    alignas(16) float localTarget_[4];
    alignas(16) float movedTarget_[4];
};

// Native468AF0 does not read ECX. All four original stack cells are retained,
// and in particular the offset pointer is read only after the first calls.
void NFS_THISCALL ReaimCameraTransform(void*, float*, const float*,
                                      const float*, const float*);
} // namespace nfs::camera
