#pragma once
#include "core/original.h"
#include <cstddef>

namespace nfs::render { struct SceneView; }
namespace nfs::car {
struct CarRenderArguments;
struct RenderDispatchFrame;
struct RenderMotionFrame;
struct CarControlArguments;
struct CarControlTargets;
struct CarBodyAnimationArguments;
struct CarEngineArguments;
struct CarCreationArguments;
struct CarRenderConstruction;
struct CarRenderDestruction;
struct CarEffectArguments;
struct CarEffectResources;
struct CarEffectResourceRecord;
struct CarEffectNode;
struct CarEngineSource;
struct CarRenderPoseBanks;
struct CarBodyAnimationFrame;
struct RoadNoiseShape;
struct RoadNoiseAddArguments;
struct RoadNoiseUpdateArguments;
struct CarAttachmentSource;
struct CarAttachmentNode;
struct __attribute__((may_alias)) CarAttachmentRing {
    CarAttachmentNode* volatile next;
    CarAttachmentNode* volatile previous;
};
static_assert(sizeof(CarAttachmentRing) == 8);
struct __attribute__((may_alias)) RenderFrameState {
    unsigned char unk_00[0x50];
    unsigned damageWords[4];
    volatile unsigned motionFlags;
    volatile unsigned lightFlags;
    unsigned char unk_68[8];
    volatile unsigned char flashing;
    volatile unsigned char lampState;
};
static_assert(offsetof(RenderFrameState, damageWords) == 0x50);
static_assert(offsetof(RenderFrameState, motionFlags) == 0x60);
static_assert(offsetof(RenderFrameState, lightFlags) == 0x64);
static_assert(offsetof(RenderFrameState, flashing) == 0x70);
static_assert(offsetof(RenderFrameState, lampState) == 0x71);

// The original first formal starts as a state pointer and becomes the
// rounded speed at 756573; the state itself has already been retained.
struct __attribute__((may_alias)) RenderFrameArguments {
    volatile unsigned stateOrSpeedBits;
    volatile unsigned stepBits;
};
static_assert(sizeof(RenderFrameArguments) == 8);
struct RenderInfoFrame;

// Borrowed view of the existing render connection. Attachment blocks retain
// the original FastMem pool and connection lifetime; the view adds no storage.
struct __attribute__((may_alias)) CarRenderConn {
    CarRenderConn* InitializeIncoming(volatile CarCreationArguments&);
    void Destroy();
    CarRenderConn* DeleteIncoming(const volatile unsigned char& flags);
    unsigned FindPart(int column);
    unsigned HidePart(int column);
    unsigned ShowPart(int column);
    int IsSettled() const;
    int IsActive() const;
    void FinishLoading();
    void BuildRenderMatrix(void*);
    void HandleRenderEvent(int mode);
    void UpdatePartsIncoming(volatile CarControlArguments&);
    void UpdateSteeringIncoming(volatile CarControlArguments&);
    void UpdateEngineIncoming(volatile CarEngineArguments&);
    void UpdateEnginePose();
    void UpdateEffectsIncoming(volatile CarEffectArguments&);
    void UpdateBodyAnimationIncoming(volatile CarBodyAnimationArguments&);
    void AddRoadNoiseIncoming(volatile RoadNoiseAddArguments&);
    void UpdateRoadNoiseIncoming(volatile RoadNoiseUpdateArguments&);
    void BuildMotionIncoming(const volatile unsigned& stepBits);
    void AttachIncoming(CarAttachmentSource* const volatile& source);
    void SetHidden(unsigned char hidden);
    void UpdateIncoming(volatile RenderFrameArguments&);
    void RenderIncoming(volatile CarRenderArguments&);
    void FetchIncoming(const volatile unsigned& stepBits);

    unsigned char unk_00[0x1c];
    const signed char* volatile attachmentProfile;
    unsigned char unk_20[8];
    volatile int lifecycle;
    unsigned char unk_2c[8];
    const void* volatile renderBasis;
    const float* velocity;
    unsigned char unk_3c[8];
    RenderInfoFrame* volatile renderInfo;
    unsigned char unk_48[8];
    volatile unsigned renderOrigin[4];
    volatile unsigned char framePending;
    unsigned char unk_61[0x13];
    void* volatile wheelServices[4];
    unsigned char unk_84[0x31c];
    volatile float phase;
    unsigned char unk_3a4[0x14];
    volatile float attachmentSectorAngle;
    volatile unsigned partFlags[3];
    volatile unsigned steeringRequiredCount;
    volatile unsigned steeringSupportCount;
    volatile float steeringDistance;
    unsigned char unk_3d4[4];
    volatile unsigned steeringEventBits;
    volatile float steering[2];
    CarAttachmentRing primaryAttachments;
    CarAttachmentRing secondaryAttachments;
    unsigned char unk_3f4[4];
    volatile unsigned weatherFlags;
private:
    static void DestroyBody(void*);
    static void ReleaseDestructionStage(void*);
    static void FinishDestruction(void*);
    void DestroyWheelServices();
    static void ConstructBody(void*);
    static void UnwindConstruction(void*);
    static void ReleaseConstructionStage(void*);
    void InitializeCreationDefaults(CarRenderConstruction&);
    void BindCreationCollections(CarRenderConstruction&);
    void BuildWheelServices(CarRenderConstruction&);
    void FinishCreation(volatile CarCreationArguments&);
    const CarEffectResourceRecord* ReadEffectResources(CarEffectResources&);
    void DisableAttachedEffects();
    void UpdatePrimaryEffects(CarEffectNode*, const CarEffectResources&,
                              volatile CarEffectArguments&, unsigned contextBits);
    void UpdateSecondaryEffects(const CarEffectResources&,
                                volatile CarEffectArguments&, unsigned contextBits);
    void SettleEngineCarry(CarEngineSource&, volatile CarEngineArguments&);
    void SettleEngineLevels(CarEngineSource&, volatile CarEngineArguments&);
    void RetainPoseBanks(CarRenderPoseBanks&);
    void TurnEnginePose();
    void RestorePoseBanks(CarRenderPoseBanks&);
    void LimitPoseSupports();
    void SelectRoadNoiseShape(RoadNoiseShape&, unsigned mask);
    void PublishRoadNoiseIntensity(volatile RoadNoiseUpdateArguments&);
    void PrepareBodyMotion(CarBodyAnimationFrame&, volatile CarBodyAnimationArguments&);
    void MapBodyPulls(CarBodyAnimationFrame&, volatile CarBodyAnimationArguments&);
    bool CanUpdateSteering(float reach, unsigned overrideActive);
    void WalkSteering(CarControlTargets&, volatile CarControlArguments&, float bound, float step);
    void PublishMotionRates(RenderMotionFrame&);
    void RebaseMotionPose(RenderMotionFrame&);
    void ConfigureAttachmentSector(CarAttachmentSource&);
    unsigned BeginRenderFrame();
    bool AcceptRenderView(RenderDispatchFrame&, volatile CarRenderArguments&);
    bool PrepareRenderPose(RenderDispatchFrame&, volatile CarRenderArguments&);
    void SubmitRenderFrame(RenderDispatchFrame&, volatile CarRenderArguments&);
    void PublishState(RenderInfoFrame&, RenderFrameState&,
                      volatile RenderFrameArguments&);
    void PublishMotion(RenderInfoFrame&, volatile RenderFrameArguments&);
    void UpdateWeather();
    void FinishFrame();
};
static_assert(offsetof(CarRenderConn, attachmentProfile) == 0x1c);
static_assert(offsetof(CarRenderConn, wheelServices) == 0x74);
static_assert(offsetof(CarRenderConn, attachmentSectorAngle) == 0x3b8);
static_assert(offsetof(CarRenderConn, partFlags) == 0x3bc);
static_assert(offsetof(CarRenderConn, steeringRequiredCount) == 0x3c8);
static_assert(offsetof(CarRenderConn, steeringSupportCount) == 0x3cc);
static_assert(offsetof(CarRenderConn, steeringDistance) == 0x3d0);
static_assert(offsetof(CarRenderConn, primaryAttachments) == 0x3e4);
static_assert(offsetof(CarRenderConn, secondaryAttachments) == 0x3ec);
static_assert(offsetof(CarRenderConn, lifecycle) == 0x28);
static_assert(offsetof(CarRenderConn, velocity) == 0x38);
static_assert(offsetof(CarRenderConn, renderInfo) == 0x44);
static_assert(offsetof(CarRenderConn, framePending) == 0x60);
static_assert(offsetof(CarRenderConn, phase) == 0x3a0);
static_assert(offsetof(CarRenderConn, steering) == 0x3dc);
static_assert(offsetof(CarRenderConn, weatherFlags) == 0x3f8);
static_assert(sizeof(CarRenderConn) == 0x3fc);

// 75D320: thiscall3/RET12; the description is a borrowed original cell.
CarRenderConn* NFS_THISCALL ConstructCarRenderConnection(CarRenderConn*, void*, unsigned, void*);
// 75D710: thiscall0/RET0; 75E750: thiscall1/RET4, late borrowed flags BYTE.
void NFS_THISCALL DestroyCarRenderConnection(CarRenderConn*);
CarRenderConn* NFS_THISCALL DeleteCarRenderConnection(CarRenderConn*, unsigned flags);

// 75E6C0: cdecl1/RET0, owns the block until construction succeeds.
CarRenderConn* CreateCarRenderConnection(void* request);

// 745BC0 / 7459F0: thiscall2, RET8. Both original formal words are
// borrowed because the native entries publish scratch values into them.
void NFS_THISCALL UpdateCarRenderParts(CarRenderConn*, unsigned, RenderFrameState*);
void NFS_THISCALL UpdateCarRenderSteering(CarRenderConn*, unsigned, RenderFrameState*);
// 7561C0: thiscall2/RET8, holder is borrowed through all lookups and nodes.
void NFS_THISCALL UpdateCarAttachedEffects(CarRenderConn*, RenderFrameState*, unsigned contextBits);
// 745F20 /747050: actual thiscall2 RET8 / unused-word thiscall1 RET4.
void NFS_THISCALL UpdateCarEngineAnimation(CarRenderConn*, unsigned, RenderFrameState*);
void NFS_THISCALL UpdateCarEnginePose(CarRenderConn*, unsigned);
// 746440: thiscall2/RET8, amount and source cells become body pull scratch.
void NFS_THISCALL UpdateCarBodyAnimation(CarRenderConn*, unsigned, RenderFrameState*);
// 7390B0 /745C70: thiscall3/RET12. Original words become ratio/wave/sine scratch.
void NFS_THISCALL AddCarRoadNoise(CarRenderConn*, unsigned, unsigned, const RoadNoiseShape*);
void NFS_THISCALL UpdateCarRoadNoise(CarRenderConn*, unsigned, unsigned, RenderFrameState*);

// 739250: thiscall1/RET4, raw step cell remains borrowed across callbacks.
void NFS_THISCALL BuildCarRenderMotionFrame(CarRenderConn*, unsigned stepBits);

// 750B20 / 747510: thiscall1, RET4.
void NFS_THISCALL AttachCarRenderSource(CarRenderConn*, CarAttachmentSource*);
void NFS_THISCALL SetCarRenderHidden(CarRenderConn*, unsigned char);

// 7564C0: thiscall2, original state cell followed by a raw F32 step word.
void NFS_THISCALL UpdateCarRenderConnection(CarRenderConn*, RenderFrameState*, unsigned stepBits);
// 750E20 thiscall2 / RET8 and 756660 thiscall1 / RET4.
void NFS_THISCALL RenderCarRenderConnection(CarRenderConn*, render::SceneView*, unsigned);
void NFS_THISCALL FetchCarRenderConnection(CarRenderConn*, unsigned stepBits);
}  // namespace nfs::car

namespace nfs::car {
unsigned NFS_THISCALL FindVehicleRenderPart(CarRenderConn*, int);
}

static_assert(offsetof(nfs::car::CarRenderConn, renderBasis) == 0x34);
static_assert(offsetof(nfs::car::CarRenderConn, renderOrigin) == 0x50);
static_assert(offsetof(nfs::car::CarRenderConn, steeringEventBits) == 0x3d8);
