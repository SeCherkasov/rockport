#pragma once
#include <cstddef>
#include "core/original.h"
namespace nfs::message { struct ActionQueue; }
namespace nfs::camera {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern unsigned primaryCameraSpeedModifier __asm__("primaryCameraSpeedModifier");
extern unsigned secondaryCameraSpeedModifier __asm__("secondaryCameraSpeedModifier");
#endif

[[gnu::always_inline]] inline unsigned& PrimaryCameraSpeedModifier() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return primaryCameraSpeedModifier;
#else
    return *reinterpret_cast<unsigned*>(0x00911098u);
#endif
}

[[gnu::always_inline]] inline unsigned& SecondaryCameraSpeedModifier() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return secondaryCameraSpeedModifier;
#else
    return *reinterpret_cast<unsigned*>(0x0091109cu);
#endif
}

// Descriptive owner of the recorded-input movement at table894E00.
// B0 allocation is witnessed by the direct constructor481680.
struct __attribute__((may_alias)) InputDrivenCameraMover {
    volatile unsigned table;
    unsigned char unk_04[0x18];
    void* volatile renderer;
    unsigned char unk_20[0x60];
    volatile float liftInput, planarInput, axisInput, quarterInput;
    volatile short headingRate, elevationRate;
    unsigned char unk_94[8];
    void* volatile inputHandle;
    volatile unsigned savedRendererBC;
    message::ActionQueue* volatile inputs;
    unsigned char unk_a8[8];

    InputDrivenCameraMover* Construct(volatile unsigned& actualRecord,
        const float* const volatile& actualOrigin,
        const float* const volatile& actualExtent,
        void* const volatile& actualHandle);
    void Destroy();
    static InputDrivenCameraMover* DeleteArgument(InputDrivenCameraMover*,
        const volatile unsigned& actualFlags);
    void ApplyInputs();
    void UpdateArgument(const volatile float& actualStep);
private:
    struct Lifetime;
    struct FrameState;
    static void ConstructBody(void*);
    static void DestroyBody(void*);
    static void UnwindLifetime(void*);
    static void ReleaseAllocation(void*);
    void SeedPositions(Lifetime&, const float* heldOrigin);
    void DispatchInput(unsigned identifier, unsigned valueBits);
    void PlaceCameraOnGround();
    void RefreshDrift();
    void ApplyPendingPositions();
    void ReadHeading(FrameState&);
    void IntegrateHeadingAndLift(FrameState&, const volatile float&);
    void TranslateFromRenderer(FrameState&, const volatile float&);
    void TranslateQuarterTurn(FrameState&, const volatile float&);
    void BuildAndSubmit(const volatile float&);
};
static_assert(sizeof(InputDrivenCameraMover)==0xb0);
static_assert(offsetof(InputDrivenCameraMover,renderer)==0x1c);
static_assert(offsetof(InputDrivenCameraMover,liftInput)==0x80);
static_assert(offsetof(InputDrivenCameraMover,planarInput)==0x84);
static_assert(offsetof(InputDrivenCameraMover,axisInput)==0x88);
static_assert(offsetof(InputDrivenCameraMover,quarterInput)==0x8c);
static_assert(offsetof(InputDrivenCameraMover,headingRate)==0x90);
static_assert(offsetof(InputDrivenCameraMover,elevationRate)==0x92);
static_assert(offsetof(InputDrivenCameraMover,inputHandle)==0x9c);
static_assert(offsetof(InputDrivenCameraMover,savedRendererBC)==0xa0);
static_assert(offsetof(InputDrivenCameraMover,inputs)==0xa4);
void* __attribute__((noipa,optimize("no-optimize-sibling-calls"))) NFS_THISCALL
ConstructInputDrivenCameraMover(void*,unsigned,const float*,const float*,void*);
}  // namespace nfs::camera
