#pragma once
#include <cstddef>
#include "core/original.h"
namespace nfs::camera {
// Descriptive name: ctor47AF20, table894EE0, full update4774B0.
// 477240 is its destructor, not the constructor named by the former header.
struct __attribute__((may_alias)) OrbitCameraMover {
    volatile unsigned table;
    unsigned char unk_04[0x18];
    void* volatile renderer;
    unsigned char unk_20[0x60];
    void* volatile target;
    volatile unsigned heading, elevation, radius;
    volatile unsigned offset[3];
    unsigned char unk_9c[4];
    volatile unsigned lensAngle, rendererB4, rendererB8;
    unsigned char unk_ac[4];
    float frame[16];

    OrbitCameraMover* Construct(unsigned recordIndex,
        void* const volatile& actualTarget,
        const volatile unsigned char& actualFlip);
    void Destroy();
    static OrbitCameraMover* DeleteArgument(OrbitCameraMover*,
        const volatile unsigned& actualFlags);
    void ResetOrbit();
    void ConfigureArgument(const volatile unsigned* actualWords);
    void MarkRenderer();
    void BuildFrame();
    void UpdateArgument(const volatile unsigned& actualStep);
private:
    struct Construction;
    static void ConstructBody(void*);
    static void UnwindConstruction(void*);
    struct FrameState;
    void PreparePlanarOrbit(FrameState&);
    void FinishOrbitFrame(FrameState&);
    void FlipHeading();
    void PublishLens();
    void PublishRendererWords();
    void SubmitFrame(const volatile unsigned& actualStep);
};
static_assert(offsetof(OrbitCameraMover, renderer)==0x1c);
static_assert(offsetof(OrbitCameraMover, target)==0x80);
static_assert(offsetof(OrbitCameraMover, heading)==0x84);
static_assert(offsetof(OrbitCameraMover, elevation)==0x88);
static_assert(offsetof(OrbitCameraMover, radius)==0x8c);
static_assert(offsetof(OrbitCameraMover, offset)==0x90);
static_assert(offsetof(OrbitCameraMover, lensAngle)==0xa0);
static_assert(offsetof(OrbitCameraMover, rendererB4)==0xa4);
static_assert(offsetof(OrbitCameraMover, rendererB8)==0xa8);
static_assert(offsetof(OrbitCameraMover, frame)==0xb0);
void* __attribute__((noipa,optimize("no-optimize-sibling-calls"))) NFS_THISCALL ConstructOrbitCameraMover(
    void*, unsigned recordIndex, void* target, unsigned flipWord);
}  // namespace nfs::camera
