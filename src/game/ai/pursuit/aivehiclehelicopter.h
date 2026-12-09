#pragma once

#include <cstddef>
#include "game/ai/pursuit/aivehiclepursuit.h"

namespace nfs::ai {

// AIVehicleHelicopter, as its methods read it: the AIVehiclePursuit
// (0x7A4 bytes), the IAIHelicopter part at +0x7A4 and the words after it.
// Methods of the IPursuitAI part are entered with `this` at +0x758, those
// of the IAIHelicopter part at +0x7A4. The size is the allocator operand
// of the factory. Named overlays below cover only fields used by these methods.
// The fields at +0x7F0 are from the bodies at 0x004325B0, found through the
// tables its constructor stores. The field at +0x7D8 is from the body at
// 0x00423510.
struct __attribute__((may_alias)) AIVehicleHelicopter {
    // Cdecl factory borrows its true owner word until allocation completes.
    static void* Create(unsigned owner) __attribute__((naked, noipa));
    ::nfs::ai::AIVehiclePursuit base;
    union { unsigned field_7a4; const void* volatile helicopterTable; };
    union { unsigned char pad_7a8[0x4]; void* volatile helicopterRegistry; };
    float field_7ac;
    float field_7b0;
    float field_7b4;
    float field_7b8;
    float field_7bc;
    float field_7c0;
    union {
        unsigned char pad_7c4[0x10];
        struct { volatile float lastSeenTarget[3]; unsigned unk_7d0; };
    };
    unsigned char field_7d4;
    union { unsigned char field_7d5; volatile unsigned char hiddenTargetLatch; };
    unsigned char pad_7d6[0x2];
    union { float field_7d8; volatile float fuelRemaining; };
    unsigned field_7dc;
    unsigned field_7e0;
    unsigned char pad_7e4[0xc];
    unsigned char field_7f0;
    unsigned char pad_7f1[0x3];
    unsigned char field_7f4;
    unsigned char pad_7f5[0x3f];
    unsigned char field_834;
    unsigned char pad_835[0x3f];
    unsigned char field_874;
    unsigned char pad_875[0x3b];
    void* field_8b0;
    unsigned char pad_8b4[0xc];

    // IPursuitAI fronts receive this at +0x758; the other fronts receive
    // the complete vehicle. Only the entry bridge transports physical cells.
    struct FlightInterface;
    static unsigned HasActiveVehicle();
    static void ClearActiveVehicle();
    static void* NFS_THISCALL GetHeliSheetCoord(AIVehicleHelicopter*);
    unsigned char CanSeeTarget(void* target);
    void Destroy();
    static void* NFS_THISCALL Delete(void* storage, unsigned flags)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL RestrictPointToRoadNet(void* pursuitPart, void* destination)
        __attribute__((naked, noipa));
    static void NFS_THISCALL AvoidCamera(AIVehicleHelicopter*, float* result)
        __attribute__((naked, noipa));
    static void NFS_THISCALL OnDriving(AIVehicleHelicopter*, unsigned unused)
        __attribute__((naked, noipa));
    static void NFS_THISCALL Update(AIVehicleHelicopter*, float elapsed)
        __attribute__((naked, noipa));
    static unsigned char NFS_THISCALL StartPath(void* pursuitPart, const void*)
        __attribute__((naked, noipa));
    static void NFS_THISCALL SteerToNavigation(void* pursuitPart, void*, float,
                                              unsigned, unsigned)
        __attribute__((naked, noipa));
    static unsigned char NFS_THISCALL CheckHeightSheets(AIVehicleHelicopter*,
        const float*, const float*, const float*, float*, float*)
        __attribute__((naked, noipa));
    static void NFS_THISCALL BurnFuel(AIVehicleHelicopter*, unsigned elapsedWord)
        __attribute__((naked, noipa));

private:
    static void SetActiveVehicle(AIVehicleHelicopter* vehicle);
    struct Creation;
    static void* RunCreation(const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static void BuildCreation(void*) __attribute__((noipa, force_align_arg_pointer));
    static void ReleaseCreation(void*) __attribute__((noipa, force_align_arg_pointer));
    struct RoadProjection;
    static void ExecuteRoadProjection(void*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    void PrepareRoadProjection(RoadProjection& projection);
    void ReadRoadProjectionReference(RoadProjection& projection);
    void ProjectRoadDestination(RoadProjection& projection, const volatile unsigned* destinationCell);
    struct CameraAvoidance;
    static void ExecuteCameraAvoidance(AIVehicleHelicopter*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    void CaptureCameraAvoidance(CameraAvoidance& state);
    void PredictCameraSphere(CameraAvoidance& state);
    bool FindCameraCrossing(CameraAvoidance& state);
    void PublishCameraAvoidance(CameraAvoidance& state, const volatile unsigned* resultCell);
    struct DrivingState;
    static void ExecuteDriving(AIVehicleHelicopter*)
        __attribute__((noipa, force_align_arg_pointer));
    void CaptureDrivingVectors(DrivingState& state);
    void ProbeDrivingCeiling(DrivingState& state);
    void MeasureDrivingDemand(DrivingState& state);
    void ControlDrivingBrake(DrivingState& state);
    void ShapeDrivingDemand(DrivingState& state);
    void PublishDrivingDemand(DrivingState& state);
    struct UpdateState;
    static void ExecuteUpdate(AIVehicleHelicopter*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    void RefreshUpdateTarget();
    void RefreshBoundaryState(const volatile unsigned& elapsed);
    void ForwardUpdateElapsed(unsigned elapsed);
    void MatchGroundHeight(UpdateState& state);
    struct Sight;
    struct HeightCorrection;
    struct Destruction;
    static unsigned char ExecuteStartPath(void*, volatile unsigned*) __attribute__((noipa));
    static void ExecuteNavigation(void*, volatile unsigned*) __attribute__((noipa));
    static unsigned char ExecuteHeightSheets(AIVehicleHelicopter*, volatile unsigned*)
        __attribute__((noipa));
    static void ExecuteFuel(AIVehicleHelicopter*, volatile unsigned*) __attribute__((noipa));
    bool IsHiddenTarget(Sight& sight, void* target);
    unsigned ReadSightRange(Sight& sight);
    void ReadSightDirection(Sight& sight);
    bool HasClearSightLine(Sight& sight);
    unsigned char RetainLastSighting(Sight& sight);
    void LiftNavigationPoint(void* navigation, const volatile unsigned& height);
    void MatchNavigationVelocity(void* navigation, unsigned direct);
    void ReadHeightProbe(HeightCorrection& correction, volatile unsigned* arguments);
    void BendProbeCorrection(HeightCorrection& correction, volatile unsigned* arguments);
    unsigned char LiftAimAboveSheet(HeightCorrection& correction);
    void ApplySheetVelocity(HeightCorrection& correction);
    void SelectExitGoal(volatile unsigned& elapsedOrGoal);
    static void RunDestruction(void*);
    static void ReleaseDestruction(void*);
};

// A view of the proven IAIHelicopter state prefix at complete-vehicle +0x7A4.
// This is not a constructor, ownership claim, or complete interface extent.
struct __attribute__((may_alias)) AIVehicleHelicopter::FlightInterface {
    unsigned unk_00, unk_04;
    volatile float destinationVelocity[3];
    unsigned char unk_14[0x18];
    union { volatile float desiredHeight; volatile unsigned desiredHeightWord; };
    volatile unsigned char strafeEnabled;
    unsigned char unk_31[3];
    union { volatile float fuelRemaining; volatile unsigned fuelWord; };
    union { volatile float shadowScale; volatile unsigned shadowScaleWord; };
    union { volatile float dustIntensity; volatile unsigned dustIntensityWord; };

    // Native409980: TC1 at complete+7A4; S4 becomes the coverage byte.
    // Full EAX retains provider/status residue above its Boolean AL.
    unsigned FilterAltitude(float* position);
    static unsigned NFS_THISCALL FilterAltitudeEntry(FlightInterface*, float*)
        __attribute__((naked, noipa));
    static float* NFS_THISCALL SetDestinationVelocity(FlightInterface*, const float*);
    static void NFS_THISCALL RefillFuel(FlightInterface*);
    static float NFS_THISCALL GetDesiredHeight(FlightInterface*);
    static void NFS_THISCALL SetDesiredHeight(FlightInterface*, unsigned word);
    static unsigned char NFS_THISCALL IsStrafing(FlightInterface*);
    static float NFS_THISCALL GetFuelRemaining(FlightInterface*);
    static void NFS_THISCALL SetShadowScale(FlightInterface*, unsigned word);
    static float NFS_THISCALL GetShadowScale(FlightInterface*);
    static void NFS_THISCALL SetDustIntensity(FlightInterface*, unsigned word);
    static float NFS_THISCALL GetDustIntensity(FlightInterface*);
private:
    struct AltitudeFrame;
    static unsigned FilterAltitudeIncoming(FlightInterface*, AltitudeFrame*, float*)
        __attribute__((noipa, force_align_arg_pointer));
    void PrepareAltitudePoint(AltitudeFrame&, const float*);
    void CopyDestinationVelocity(const float* source);
    void ScaleDestinationVelocity();
    void BlendDestinationVelocity(const float* source);
    void* FindFuelTuning();
};
static_assert(offsetof(AIVehicleHelicopter::FlightInterface, destinationVelocity) == 0x8);
static_assert(offsetof(AIVehicleHelicopter::FlightInterface, desiredHeight) == 0x2c);
static_assert(offsetof(AIVehicleHelicopter::FlightInterface, strafeEnabled) == 0x30);
static_assert(offsetof(AIVehicleHelicopter::FlightInterface, fuelRemaining) == 0x34);
static_assert(offsetof(AIVehicleHelicopter::FlightInterface, shadowScale) == 0x38);
static_assert(offsetof(AIVehicleHelicopter::FlightInterface, dustIntensity) == 0x3c);
static_assert(sizeof(AIVehicleHelicopter::FlightInterface) == 0x40);

static_assert(offsetof(AIVehicleHelicopter, field_7a4) == 0x7a4);
static_assert(offsetof(AIVehicleHelicopter, field_7ac) == 0x7ac);
static_assert(offsetof(AIVehicleHelicopter, field_7b0) == 0x7b0);
static_assert(offsetof(AIVehicleHelicopter, field_7b4) == 0x7b4);
static_assert(offsetof(AIVehicleHelicopter, field_7b8) == 0x7b8);
static_assert(offsetof(AIVehicleHelicopter, field_7bc) == 0x7bc);
static_assert(offsetof(AIVehicleHelicopter, field_7c0) == 0x7c0);
static_assert(offsetof(AIVehicleHelicopter, field_7d4) == 0x7d4);
static_assert(offsetof(AIVehicleHelicopter, field_7d5) == 0x7d5);
static_assert(offsetof(AIVehicleHelicopter, field_7d8) == 0x7d8);
static_assert(offsetof(AIVehicleHelicopter, field_7dc) == 0x7dc);
static_assert(offsetof(AIVehicleHelicopter, field_7e0) == 0x7e0);
static_assert(offsetof(AIVehicleHelicopter, field_7f0) == 0x7f0);
static_assert(offsetof(AIVehicleHelicopter, field_7f4) == 0x7f4);
static_assert(offsetof(AIVehicleHelicopter, field_834) == 0x834);
static_assert(offsetof(AIVehicleHelicopter, field_874) == 0x874);
static_assert(offsetof(AIVehicleHelicopter, field_8b0) == 0x8b0);
static_assert(offsetof(AIVehicleHelicopter, lastSeenTarget) == 0x7c4);
static_assert(offsetof(AIVehicleHelicopter, helicopterRegistry) == 0x7a8);
static_assert(sizeof(AIVehicleHelicopter) == 0x8c0);

// These two native fronts have no borrowed formal reloads.
unsigned char NFS_THISCALL HelicopterCanSeeTarget(void* pursuitPart, void* target);
void NFS_THISCALL HelicopterDestroy(void* owner);

}  // namespace nfs::ai
