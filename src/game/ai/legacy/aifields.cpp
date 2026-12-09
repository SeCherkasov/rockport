#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/ai/pursuit/aipursuit.h"
#include "game/ai/pursuit/aiperpvehicle.h"
#include "game/ai/vehicles/aivehicle.h"
#include "game/ai/vehicles/aivehiclehuman.h"
#include "game/ai/pursuit/aivehiclepursuit.h"
#include "core/original_data/shared/objects.h"

// The small bodies of the AI: field access, empty hooks and constants, for
// AIPursuit and the vehicles it drives.
//
// They came out of msvc/, where the shape batches had put them -- a getter is
// a getter whoever owns it, and the address was the only name they had. Two
// witnesses moved them here and the two were established apart: the class each
// name carries (AIPursuit thirty-two of them, AIVehicle eighteen, AIPerpVehicle
// fourteen, AIVehiclePursuit twelve, the helicopter and the human driver nine
// and six) and the translation unit EA compiled them in, which is zAI.obj for
// all one hundred and nine. Their addresses span 0x00404EA0..0x00440000 and
// prove nothing by themselves; the routing verdict for most of them still says
// msvc, and it is wrong for the reason docs/RULES.md gives -- the vtable
// neighbours it counts are our own early template batches.
//
// Most of OnDebugDraw is empty in the retail build, and so is much of what the
// pursuit tells its vehicles; where the original does nothing but return, the
// operand of its ret is the whole signature.

namespace nfs::ai {
namespace {

// Field access off an object base, by offset. The offsets are read from the
// disassembler; nothing here knows the layout of the objects themselves.
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// 0x00404EA0
void NFS_STDCALL AITrafficManager_OnRemovedVehicleCache(unsigned) {}
// 0x00404FE0
void AITrafficManager_OnDebugDraw() {}
// 0x004062F0
void NFS_STDCALL AICopManager_MessageSetAutoSpawnMode(unsigned) {}
// 0x00406550
void AICopManager_OnDebugDraw() {}
// 0x00407CB0
void AIActionRace_OnDebugDraw() {}
// 0x004080B0
void AIVehicleHuman_OnDebugDraw() {}
// 0x00408A10
void NFS_STDCALL AIVehicle_OnCollision(unsigned) {}
// 0x00408D70
void AIVehicle_OnDebugDraw() {}
// 0x00409040
void NFS_THISCALL AIPerpVehicle_SetCostToState(void* self, unsigned value) { At<unsigned>(self, 0x20) = value; }
// 0x00409050
unsigned NFS_THISCALL AIPerpVehicle_GetCostToState(void* self) { return At<unsigned>(self, 0x20); }
// 0x00409400
float NFS_THISCALL AIPerpVehicle_GetHeat(void* self) { return At<float>(self, 0x1c); }
// 0x00409580
float NFS_THISCALL AIPerpVehicle_GetLastTrafficHitTime(void* self) { return At<float>(self, 0x64); }
// 0x0040AE70
unsigned NFS_THISCALL AIPursuit_GetTarget(void* self) { return At<unsigned>(self, 0x74); }
// 0x0040AFB0
void AIPursuit_OnDebugDraw() {}
// 0x00413EC0
bool AIActionRace_IsFinished() { return false; }
// 0x00431C30
void NFS_THISCALL AIVehicle_SetAvoidableRadius(void* self, unsigned value) { At<unsigned>(self, 0x7c) = value; }
// 0x00431C40
unsigned AIVehicle_GetSplinePath() { return 0; }
// 0x00431C50
unsigned NFS_THISCALL AIVehicle_GetDriveToNav(void* self) { return At<unsigned>(self, 0x24); }
// 0x00431C60
unsigned char NFS_THISCALL AIVehicle_GetDrivableToDriveToNav(void* self) {
    // `self` is the part at +0x4C of the ::nfs::ai::AIVehicle.
    auto* const aivehicle = reinterpret_cast<::nfs::ai::AIVehicle*>(
        static_cast<unsigned char*>(self) - 0x4c);
    return aivehicle->field_80;
}
// 0x00431C70
float NFS_THISCALL AIVehicle_GetDriveSpeed(void* self) { return At<float>(self, 0x38); }
// 0x00431C80
void NFS_THISCALL AIVehicle_SetDriveSpeed(void* self, unsigned value) { At<unsigned>(self, 0x38) = value; }
// 0x00431C90
void* NFS_THISCALL AIVehicle_GetDriveTarget(void* self) { return &At<unsigned char>(self, 0x3c); }
// 0x00431CA0
unsigned NFS_THISCALL AIVehicle_GetDriveFlags(void* self) { return At<unsigned>(self, 0x80); }
// 0x00431CF0
void NFS_THISCALL AIVehicle_DoDriving(void* self, unsigned value) { At<unsigned>(self, 0x80) = value; }
// 0x00431D20
unsigned NFS_THISCALL AIVehicle_GetTarget(void* self) { return At<unsigned>(self, 0x54); }
// 0x00431D30
unsigned char NFS_THISCALL AIVehicle_GetDrivableToTargetPos(void* self) {
    // `self` is the part at +0x4C of the ::nfs::ai::AIVehicle.
    auto* const aivehicle = reinterpret_cast<::nfs::ai::AIVehicle*>(
        static_cast<unsigned char*>(self) - 0x4c);
    return aivehicle->field_a6;
}
// 0x00431D40
float NFS_THISCALL AIVehicle_GetLastSpawnTime(void* self) { return At<float>(self, 0x64); }
// 0x00431D60
float NFS_THISCALL AIVehicle_GetTopSpeed(void* self) { return At<float>(self, 0x6ec); }
// 0x00431D70
unsigned NFS_THISCALL AIVehicle_GetPursuit(void* self) { return At<unsigned>(self, 0x70); }
// 0x00431D80
unsigned NFS_THISCALL AIVehicle_GetRoadBlock(void* self) { return At<unsigned>(self, 0x74); }
// 0x00431DB0
void* NFS_THISCALL AIVehicle_GetGoalName(void* self) { return &At<unsigned char>(self, 0x78); }
// 0x004322D0
unsigned char NFS_THISCALL AIVehiclePursuit_GetInPursuit(void* self) { return At<unsigned char>(self, 0x8); }
// 0x004322F0
unsigned char NFS_THISCALL AIVehiclePursuit_GetInFormation(void* self) {
    // `self` is the part at +0x758 of the ::nfs::ai::AIVehiclePursuit.
    auto* const pursuit = reinterpret_cast<::nfs::ai::AIVehiclePursuit*>(
        static_cast<unsigned char*>(self) - 0x758);
    return pursuit->field_778;
}
// 0x00432310
unsigned char NFS_THISCALL AIVehiclePursuit_GetInPosition(void* self) {
    // `self` is the part at +0x758 of the ::nfs::ai::AIVehiclePursuit.
    auto* const pursuit = reinterpret_cast<::nfs::ai::AIVehiclePursuit*>(
        static_cast<unsigned char*>(self) - 0x758);
    return pursuit->field_779;
}
// 0x00432340
void* NFS_THISCALL AIVehiclePursuit_GetPursuitOffset(void* self) { return &At<unsigned char>(self, 0x24); }
// 0x00432370
void* NFS_THISCALL AIVehiclePursuit_GetInPositionOffset(void* self) {
    // `self` is the part at +0x758 of the ::nfs::ai::AIVehiclePursuit.
    auto* const pursuit = reinterpret_cast<::nfs::ai::AIVehiclePursuit*>(
        static_cast<unsigned char*>(self) - 0x758);
    return &pursuit->field_788;
}
// 0x00432390
void* NFS_THISCALL AIVehiclePursuit_GetInPositionGoal(void* self) { return &At<unsigned char>(self, 0x3c); }
// 0x004323B0
unsigned char NFS_THISCALL AIVehiclePursuit_GetBreaker(void* self) {
    // `self` is the part at +0x758 of the ::nfs::ai::AIVehiclePursuit.
    auto* const pursuit = reinterpret_cast<::nfs::ai::AIVehiclePursuit*>(
        static_cast<unsigned char*>(self) - 0x758);
    return pursuit->field_761;
}
// 0x004323D0
unsigned char NFS_THISCALL AIVehiclePursuit_GetChicken(void* self) {
    // `self` is the part at +0x758 of the ::nfs::ai::AIVehiclePursuit.
    auto* const pursuit = reinterpret_cast<::nfs::ai::AIVehiclePursuit*>(
        static_cast<unsigned char*>(self) - 0x758);
    return pursuit->field_762;
}
// 0x004323F0
unsigned char NFS_THISCALL AIVehiclePursuit_GetDamagedByPerp(void* self) {
    // `self` is the part at +0x758 of the ::nfs::ai::AIVehiclePursuit.
    auto* const pursuit = reinterpret_cast<::nfs::ai::AIVehiclePursuit*>(
        static_cast<unsigned char*>(self) - 0x758);
    return pursuit->field_763;
}
// 0x00432410
float NFS_THISCALL AIVehiclePursuit_GetTimeSinceTargetSeen(void* self) {
    // `self` is the part at +0x758 of the ::nfs::ai::AIVehiclePursuit.
    auto* const pursuit = reinterpret_cast<::nfs::ai::AIVehiclePursuit*>(
        static_cast<unsigned char*>(self) - 0x758);
    return pursuit->field_798;
}
// 0x00432430
void* NFS_THISCALL AIVehiclePursuit_GetSupportGoal(void* self) { return &At<unsigned char>(self, 0x48); }
// 0x00432450
unsigned char NFS_THISCALL AIVehiclePursuit_WasWithinEngagementRadius(void* self) {
    // `self` is the part at +0x758 of the ::nfs::ai::AIVehiclePursuit.
    auto* const pursuit = reinterpret_cast<::nfs::ai::AIVehiclePursuit*>(
        static_cast<unsigned char*>(self) - 0x758);
    return pursuit->field_77a;
}
// 0x00433360
unsigned char NFS_THISCALL AIPerpVehicle_IsHiddenFromCars(void* self) {
    // `self` is the part at +0x758 of the ::nfs::ai::AIPerpVehicle.
    auto* const perpvehicle = reinterpret_cast<::nfs::ai::AIPerpVehicle*>(
        static_cast<unsigned char*>(self) - 0x758);
    return perpvehicle->field_784;
}
// 0x00433370
unsigned char NFS_THISCALL AIPerpVehicle_IsHiddenFromHelicopters(void* self) {
    // `self` is the part at +0x758 of the ::nfs::ai::AIPerpVehicle.
    auto* const perpvehicle = reinterpret_cast<::nfs::ai::AIPerpVehicle*>(
        static_cast<unsigned char*>(self) - 0x758);
    return perpvehicle->field_785;
}
// 0x00433380
unsigned NFS_THISCALL AIPerpVehicle_GetPendingRepPointsNormal(void* self) { return At<unsigned>(self, 0x24); }
// 0x00433390
unsigned NFS_THISCALL AIPerpVehicle_GetPendingRepPointsFromCopDestruction(void* self) {
    // `self` is the part at +0x758 of the ::nfs::ai::AIPerpVehicle.
    auto* const perpvehicle = reinterpret_cast<::nfs::ai::AIPerpVehicle*>(
        static_cast<unsigned char*>(self) - 0x758);
    return perpvehicle->field_780;
}
// 0x004333B0
unsigned NFS_THISCALL AIPerpVehicle_GetPursuitEscalationAttrib(void* self) { return At<unsigned>(self, 0x48); }
// 0x004333C0
unsigned NFS_THISCALL AIPerpVehicle_GetPursuitLevelAttrib(void* self) {
    // `self` is the part at +0x758 of the ::nfs::ai::AIPerpVehicle.
    auto* const perpvehicle = reinterpret_cast<::nfs::ai::AIPerpVehicle*>(
        static_cast<unsigned char*>(self) - 0x758);
    return perpvehicle->field_798;
}
// 0x004333D0
unsigned NFS_THISCALL AIPerpVehicle_GetPursuitSupportAttrib(void* self) {
    // `self` is the part at +0x758 of the ::nfs::ai::AIPerpVehicle.
    auto* const perpvehicle = reinterpret_cast<::nfs::ai::AIPerpVehicle*>(
        static_cast<unsigned char*>(self) - 0x758);
    return perpvehicle->field_79c;
}
// 0x004333E0
unsigned NFS_THISCALL AIPerpVehicle_GetRacerInfo(void* self) { return At<unsigned>(self, 0x4c); }
// 0x00433440
float NFS_THISCALL AIPerpVehicle_Get911CallTime(void* self) { return At<float>(self, 0x68); }
// 0x004338D0
float NFS_THISCALL AIPursuit_GetEvadeLevel(void* self) {
    auto* const obj = static_cast<AIPursuit*>(self);
    return obj->field_fc;
}
// 0x00433900
float NFS_THISCALL AIPursuit_GetBackupETA(void* self) {
    // self is the pursuit interface at +0x48; the object starts 0x48 below.
    auto* const pursuit = reinterpret_cast<AIPursuit*>(
        static_cast<unsigned char*>(self) - 0x48);
    return pursuit->field_264;
}
// 0x00433910
unsigned char NFS_THISCALL AIPursuit_IsPerpInSight(void* self) {
    // self is the pursuit interface at +0x48; the object starts 0x48 below.
    auto* const pursuit = reinterpret_cast<AIPursuit*>(
        static_cast<unsigned char*>(self) - 0x48);
    return pursuit->field_15c;
}
// 0x00433920
unsigned char NFS_THISCALL AIPursuit_IsPursuitBailed(void* self) {
    // self is the pursuit interface at +0x48; the object starts 0x48 below.
    auto* const pursuit = reinterpret_cast<AIPursuit*>(
        static_cast<unsigned char*>(self) - 0x48);
    return pursuit->field_131;
}
// 0x00433930
unsigned char NFS_THISCALL AIPursuit_IsCollapseActive(void* self) {
    // self is the pursuit interface at +0x48; the object starts 0x48 below.
    auto* const pursuit = reinterpret_cast<AIPursuit*>(
        static_cast<unsigned char*>(self) - 0x48);
    return pursuit->field_100;
}
// 0x00433980
unsigned NFS_THISCALL AIPursuit_GetRoadBlock(void* self) { return At<unsigned>(self, 0x84); }
// 0x004339C0
unsigned NFS_THISCALL AIPursuit_GetNumCopsDamaged(void* self) {
    // self is the pursuit interface at +0x48; the object starts 0x48 below.
    auto* const pursuit = reinterpret_cast<AIPursuit*>(
        static_cast<unsigned char*>(self) - 0x48);
    return static_cast<unsigned>(pursuit->field_1a4);
}
// 0x004339D0
unsigned NFS_THISCALL AIPursuit_GetTotalNumCopsInvolved(void* self) {
    // self is the pursuit interface at +0x48; the object starts 0x48 below.
    auto* const pursuit = reinterpret_cast<AIPursuit*>(
        static_cast<unsigned char*>(self) - 0x48);
    return static_cast<unsigned>(pursuit->field_180);
}
// 0x004339F0
void NFS_THISCALL AIPursuit_NotifyRoadblockDodged(void* self) {
    // self is the pursuit interface at +0x48; the object starts 0x48 below.
    auto* const pursuit = reinterpret_cast<AIPursuit*>(
        static_cast<unsigned char*>(self) - 0x48);
    ++pursuit->field_19c;
}
// 0x00433A00
void NFS_THISCALL AIPursuit_NotifyRoadblockDeployed(void* self) {
    // self is the pursuit interface at +0x48; the object starts 0x48 below.
    auto* const pursuit = reinterpret_cast<AIPursuit*>(
        static_cast<unsigned char*>(self) - 0x48);
    ++pursuit->field_1a0;
}
// 0x00433A40
void NFS_THISCALL AIPursuit_NotifyTrafficCarHit(void* self) {
    // self is the pursuit interface at +0x48; the object starts 0x48 below.
    auto* const pursuit = reinterpret_cast<AIPursuit*>(
        static_cast<unsigned char*>(self) - 0x48);
    ++pursuit->field_1b0;
}
// 0x00433A70
void NFS_THISCALL AIPursuit_NotifySpikeStripDeployed(void* self) {
    // self is the pursuit interface at +0x48; the object starts 0x48 below.
    auto* const pursuit = reinterpret_cast<AIPursuit*>(
        static_cast<unsigned char*>(self) - 0x48);
    ++pursuit->field_1c4;
}
// 0x00433AA0
void NFS_THISCALL AIPursuit_NotifyCopCarDeployed(void* self) {
    // self is the pursuit interface at +0x48; the object starts 0x48 below.
    auto* const pursuit = reinterpret_cast<AIPursuit*>(
        static_cast<unsigned char*>(self) - 0x48);
    ++pursuit->field_1cc;
}
// 0x00433AB0
void NFS_THISCALL AIPursuit_NotifySupportVehicleDeployed(void* self) {
    // self is the pursuit interface at +0x48; the object starts 0x48 below.
    auto* const pursuit = reinterpret_cast<AIPursuit*>(
        static_cast<unsigned char*>(self) - 0x48);
    ++pursuit->field_1d0;
}
// 0x00433AC0
unsigned NFS_THISCALL AIPursuit_GetNumRoadblocksDodged(void* self) {
    // self is the pursuit interface at +0x48; the object starts 0x48 below.
    auto* const pursuit = reinterpret_cast<AIPursuit*>(
        static_cast<unsigned char*>(self) - 0x48);
    return pursuit->field_19c;
}
// 0x00433AD0
unsigned NFS_THISCALL AIPursuit_GetNumRoadblocksDeployed(void* self) {
    // self is the pursuit interface at +0x48; the object starts 0x48 below.
    auto* const pursuit = reinterpret_cast<AIPursuit*>(
        static_cast<unsigned char*>(self) - 0x48);
    return pursuit->field_1a0;
}
// 0x00433AF0
unsigned NFS_THISCALL AIPursuit_GetNumPropertyDamaged(void* self) {
    // self is the pursuit interface at +0x48; the object starts 0x48 below.
    auto* const pursuit = reinterpret_cast<AIPursuit*>(
        static_cast<unsigned char*>(self) - 0x48);
    return static_cast<unsigned>(pursuit->field_1c0);
}
// 0x00433B00
unsigned NFS_THISCALL AIPursuit_GetNumTrafficCarsHit(void* self) {
    // self is the pursuit interface at +0x48; the object starts 0x48 below.
    auto* const pursuit = reinterpret_cast<AIPursuit*>(
        static_cast<unsigned char*>(self) - 0x48);
    return pursuit->field_1b0;
}
// 0x00433B10
unsigned NFS_THISCALL AIPursuit_GetNumSpikeStripsDodged(void* self) {
    // self is the pursuit interface at +0x48; the object starts 0x48 below.
    auto* const pursuit = reinterpret_cast<AIPursuit*>(
        static_cast<unsigned char*>(self) - 0x48);
    return pursuit->field_1b4;
}
// 0x00433B20
unsigned NFS_THISCALL AIPursuit_GetNumSpikeStripsDeployed(void* self) {
    // self is the pursuit interface at +0x48; the object starts 0x48 below.
    auto* const pursuit = reinterpret_cast<AIPursuit*>(
        static_cast<unsigned char*>(self) - 0x48);
    return pursuit->field_1c4;
}
// 0x00433B30
unsigned NFS_THISCALL AIPursuit_GetNumHeliSpikeStripDeployed(void* self) {
    // self is the pursuit interface at +0x48; the object starts 0x48 below.
    auto* const pursuit = reinterpret_cast<AIPursuit*>(
        static_cast<unsigned char*>(self) - 0x48);
    return pursuit->field_1c8;
}
// 0x00433B40
unsigned NFS_THISCALL AIPursuit_GetNumCopCarsDeployed(void* self) {
    // self is the pursuit interface at +0x48; the object starts 0x48 below.
    auto* const pursuit = reinterpret_cast<AIPursuit*>(
        static_cast<unsigned char*>(self) - 0x48);
    return pursuit->field_1cc;
}
// 0x00433B70
float NFS_THISCALL AIPursuit_GetTimeToBackupSpawned(void* self) {
    // self is the pursuit interface at +0x48; the object starts 0x48 below.
    auto* const pursuit = reinterpret_cast<AIPursuit*>(
        static_cast<unsigned char*>(self) - 0x48);
    return pursuit->field_264;
}
// 0x00433BD0
unsigned NFS_THISCALL AIPursuit_GetNumCopsInWave(void* self) {
    // self is the pursuit interface at +0x48; the object starts 0x48 below.
    auto* const pursuit = reinterpret_cast<AIPursuit*>(
        static_cast<unsigned char*>(self) - 0x48);
    return static_cast<unsigned>(pursuit->field_18c);
}
// 0x00433C10
unsigned char NFS_THISCALL AIPursuit_GetIsAJerk(void* self) {
    // self is the pursuit interface at +0x48; the object starts 0x48 below.
    auto* const pursuit = reinterpret_cast<AIPursuit*>(
        static_cast<unsigned char*>(self) - 0x48);
    return pursuit->field_280;
}
// 0x00433C20
float NFS_THISCALL AIPursuit_GetMinDistanceToTarget(void* self) {
    // self is the pursuit interface at +0x48; the object starts 0x48 below.
    auto* const pursuit = reinterpret_cast<AIPursuit*>(
        static_cast<unsigned char*>(self) - 0x48);
    return pursuit->field_268;
}
// 0x00433C40
unsigned char NFS_THISCALL AIPursuit_GetEnterSafehouseOnDone(void* self) {
    // self is the pursuit interface at +0x48; the object starts 0x48 below.
    auto* const pursuit = reinterpret_cast<AIPursuit*>(
        static_cast<unsigned char*>(self) - 0x48);
    return pursuit->field_288;
}
// 0x00433C90
unsigned NFS_THISCALL AIPursuit_GetNumCops(void* self) { return At<unsigned>(self, 0x20); }
// 0x00435120
unsigned char NFS_THISCALL AIVehicleHuman_GetAiControl(void* self) { return At<unsigned char>(self, 0x8); }
// 0x00435160
void* NFS_THISCALL AIVehicleHuman_GetWorldMomentPosition(void* self) { return &At<unsigned char>(self, 0xc); }
// 0x00435170
float NFS_THISCALL AIVehicleHuman_GetWorldMomentRadius(void* self) { return At<float>(self, 0x18); }
// 0x00435190
float AIVehicleHuman_GetSkill() { return *reinterpret_cast<float*>(NFS_AT(sharedUnitAndBaseInterface)); }
// 0x004351A0
unsigned char NFS_THISCALL AIVehicleHuman_IsFacingWrongWay(void* self) {
    // `self` is the part at +0x7CC of the ::nfs::ai::AIVehicleHuman.
    auto* const human = reinterpret_cast<::nfs::ai::AIVehicleHuman*>(
        static_cast<unsigned char*>(self) - 0x7cc);
    return human->field_7e8;
}
// 0x00438230
void NFS_STDCALL PursuitFormation_Update(unsigned, unsigned) {}
// 0x00438240
float PursuitFormation_GetFinisherTolerance() { return *reinterpret_cast<float*>(NFS_AT(sharedUnitAndBaseInterface)); }
// 0x00438250
float PursuitFormation_GetFinisherTime() { return *reinterpret_cast<float*>(NFS_AT(earlySharedFloatTwo)); }
// 0x00438260
float PursuitFormation_GetTimeToFinisher() { return *reinterpret_cast<float*>(NFS_AT(earlySharedFloatFour)); }
// 0x0043F720
float NFS_THISCALL RollingBlockFormation_GetFinisherTime(void* self) { return At<float>(self, 0x24); }
// 0x0043FFF0
float PitFormation_GetTimeToFinisher() { return *reinterpret_cast<float*>(NFS_AT(earlySharedFloat1p2)); }
// 0x00440000
float PitFormation_GetFinisherTolerance() { return *reinterpret_cast<float*>(NFS_AT(earlySharedFloatHalf)); }

}  // namespace nfs::ai

NFS_BIND_CODE(0x00404ea0, nfs::ai::AITrafficManager_OnRemovedVehicleCache);
NFS_DIAGNOSTIC_CODE(0x00404ea0, nfs::ai::AITrafficManager_OnRemovedVehicleCache);
NFS_BIND_CODE(0x00404fe0, nfs::ai::AITrafficManager_OnDebugDraw);
NFS_DIAGNOSTIC_CODE(0x00404fe0, nfs::ai::AITrafficManager_OnDebugDraw);
NFS_BIND_CODE(0x004062f0, nfs::ai::AICopManager_MessageSetAutoSpawnMode);
NFS_DIAGNOSTIC_CODE(0x004062f0, nfs::ai::AICopManager_MessageSetAutoSpawnMode);
NFS_BIND_CODE(0x00406550, nfs::ai::AICopManager_OnDebugDraw);
NFS_DIAGNOSTIC_CODE(0x00406550, nfs::ai::AICopManager_OnDebugDraw);
NFS_BIND_CODE(0x00407cb0, nfs::ai::AIActionRace_OnDebugDraw);
NFS_DIAGNOSTIC_CODE(0x00407cb0, nfs::ai::AIActionRace_OnDebugDraw);
NFS_BIND_CODE(0x004080b0, nfs::ai::AIVehicleHuman_OnDebugDraw);
NFS_DIAGNOSTIC_CODE(0x004080b0, nfs::ai::AIVehicleHuman_OnDebugDraw);
NFS_BIND_CODE(0x00408a10, nfs::ai::AIVehicle_OnCollision);
NFS_DIAGNOSTIC_CODE(0x00408a10, nfs::ai::AIVehicle_OnCollision);
NFS_BIND_CODE(0x00408d70, nfs::ai::AIVehicle_OnDebugDraw);
NFS_DIAGNOSTIC_CODE(0x00408d70, nfs::ai::AIVehicle_OnDebugDraw);
NFS_BIND_CODE(0x00409040, nfs::ai::AIPerpVehicle_SetCostToState);
NFS_DIAGNOSTIC_CODE(0x00409040, nfs::ai::AIPerpVehicle_SetCostToState);
NFS_BIND_CODE(0x00409050, nfs::ai::AIPerpVehicle_GetCostToState);
NFS_DIAGNOSTIC_CODE(0x00409050, nfs::ai::AIPerpVehicle_GetCostToState);
NFS_BIND_CODE(0x00409400, nfs::ai::AIPerpVehicle_GetHeat);
NFS_DIAGNOSTIC_CODE(0x00409400, nfs::ai::AIPerpVehicle_GetHeat);
NFS_BIND_CODE(0x00409580, nfs::ai::AIPerpVehicle_GetLastTrafficHitTime);
NFS_DIAGNOSTIC_CODE(0x00409580, nfs::ai::AIPerpVehicle_GetLastTrafficHitTime);
NFS_BIND_CODE(0x0040ae70, nfs::ai::AIPursuit_GetTarget);
NFS_DIAGNOSTIC_CODE(0x0040ae70, nfs::ai::AIPursuit_GetTarget);
NFS_BIND_CODE(0x0040afb0, nfs::ai::AIPursuit_OnDebugDraw);
NFS_DIAGNOSTIC_CODE(0x0040afb0, nfs::ai::AIPursuit_OnDebugDraw);
NFS_BIND_CODE(0x00413ec0, nfs::ai::AIActionRace_IsFinished);
NFS_DIAGNOSTIC_CODE(0x00413ec0, nfs::ai::AIActionRace_IsFinished);
NFS_BIND_CODE(0x00431c30, nfs::ai::AIVehicle_SetAvoidableRadius);
NFS_DIAGNOSTIC_CODE(0x00431c30, nfs::ai::AIVehicle_SetAvoidableRadius);
NFS_BIND_CODE(0x00431c40, nfs::ai::AIVehicle_GetSplinePath);
NFS_DIAGNOSTIC_CODE(0x00431c40, nfs::ai::AIVehicle_GetSplinePath);
NFS_BIND_CODE(0x00431c50, nfs::ai::AIVehicle_GetDriveToNav);
NFS_DIAGNOSTIC_CODE(0x00431c50, nfs::ai::AIVehicle_GetDriveToNav);
NFS_BIND_CODE(0x00431c60, nfs::ai::AIVehicle_GetDrivableToDriveToNav);
NFS_DIAGNOSTIC_CODE(0x00431c60, nfs::ai::AIVehicle_GetDrivableToDriveToNav);
NFS_BIND_CODE(0x00431c70, nfs::ai::AIVehicle_GetDriveSpeed);
NFS_DIAGNOSTIC_CODE(0x00431c70, nfs::ai::AIVehicle_GetDriveSpeed);
NFS_BIND_CODE(0x00431c80, nfs::ai::AIVehicle_SetDriveSpeed);
NFS_DIAGNOSTIC_CODE(0x00431c80, nfs::ai::AIVehicle_SetDriveSpeed);
NFS_BIND_CODE(0x00431c90, nfs::ai::AIVehicle_GetDriveTarget);
NFS_DIAGNOSTIC_CODE(0x00431c90, nfs::ai::AIVehicle_GetDriveTarget);
NFS_BIND_CODE(0x00431ca0, nfs::ai::AIVehicle_GetDriveFlags);
NFS_DIAGNOSTIC_CODE(0x00431ca0, nfs::ai::AIVehicle_GetDriveFlags);
NFS_BIND_CODE(0x00431cf0, nfs::ai::AIVehicle_DoDriving);
NFS_DIAGNOSTIC_CODE(0x00431cf0, nfs::ai::AIVehicle_DoDriving);
NFS_BIND_CODE(0x00431d20, nfs::ai::AIVehicle_GetTarget);
NFS_DIAGNOSTIC_CODE(0x00431d20, nfs::ai::AIVehicle_GetTarget);
NFS_BIND_CODE(0x00431d30, nfs::ai::AIVehicle_GetDrivableToTargetPos);
NFS_DIAGNOSTIC_CODE(0x00431d30, nfs::ai::AIVehicle_GetDrivableToTargetPos);
NFS_BIND_CODE(0x00431d40, nfs::ai::AIVehicle_GetLastSpawnTime);
NFS_DIAGNOSTIC_CODE(0x00431d40, nfs::ai::AIVehicle_GetLastSpawnTime);
NFS_BIND_CODE(0x00431d60, nfs::ai::AIVehicle_GetTopSpeed);
NFS_DIAGNOSTIC_CODE(0x00431d60, nfs::ai::AIVehicle_GetTopSpeed);
NFS_BIND_CODE(0x00431d70, nfs::ai::AIVehicle_GetPursuit);
NFS_DIAGNOSTIC_CODE(0x00431d70, nfs::ai::AIVehicle_GetPursuit);
NFS_BIND_CODE(0x00431d80, nfs::ai::AIVehicle_GetRoadBlock);
NFS_DIAGNOSTIC_CODE(0x00431d80, nfs::ai::AIVehicle_GetRoadBlock);
NFS_BIND_CODE(0x00431db0, nfs::ai::AIVehicle_GetGoalName);
NFS_DIAGNOSTIC_CODE(0x00431db0, nfs::ai::AIVehicle_GetGoalName);
NFS_BIND_CODE(0x004322d0, nfs::ai::AIVehiclePursuit_GetInPursuit);
NFS_DIAGNOSTIC_CODE(0x004322d0, nfs::ai::AIVehiclePursuit_GetInPursuit);
NFS_BIND_CODE(0x004322f0, nfs::ai::AIVehiclePursuit_GetInFormation);
NFS_DIAGNOSTIC_CODE(0x004322f0, nfs::ai::AIVehiclePursuit_GetInFormation);
NFS_BIND_CODE(0x00432310, nfs::ai::AIVehiclePursuit_GetInPosition);
NFS_DIAGNOSTIC_CODE(0x00432310, nfs::ai::AIVehiclePursuit_GetInPosition);
NFS_BIND_CODE(0x00432340, nfs::ai::AIVehiclePursuit_GetPursuitOffset);
NFS_DIAGNOSTIC_CODE(0x00432340, nfs::ai::AIVehiclePursuit_GetPursuitOffset);
NFS_BIND_CODE(0x00432370, nfs::ai::AIVehiclePursuit_GetInPositionOffset);
NFS_DIAGNOSTIC_CODE(0x00432370, nfs::ai::AIVehiclePursuit_GetInPositionOffset);
NFS_BIND_CODE(0x00432390, nfs::ai::AIVehiclePursuit_GetInPositionGoal);
NFS_DIAGNOSTIC_CODE(0x00432390, nfs::ai::AIVehiclePursuit_GetInPositionGoal);
NFS_BIND_CODE(0x004323b0, nfs::ai::AIVehiclePursuit_GetBreaker);
NFS_DIAGNOSTIC_CODE(0x004323b0, nfs::ai::AIVehiclePursuit_GetBreaker);
NFS_BIND_CODE(0x004323d0, nfs::ai::AIVehiclePursuit_GetChicken);
NFS_DIAGNOSTIC_CODE(0x004323d0, nfs::ai::AIVehiclePursuit_GetChicken);
NFS_BIND_CODE(0x004323f0, nfs::ai::AIVehiclePursuit_GetDamagedByPerp);
NFS_DIAGNOSTIC_CODE(0x004323f0, nfs::ai::AIVehiclePursuit_GetDamagedByPerp);
NFS_BIND_CODE(0x00432410, nfs::ai::AIVehiclePursuit_GetTimeSinceTargetSeen);
NFS_DIAGNOSTIC_CODE(0x00432410, nfs::ai::AIVehiclePursuit_GetTimeSinceTargetSeen);
NFS_BIND_CODE(0x00432430, nfs::ai::AIVehiclePursuit_GetSupportGoal);
NFS_DIAGNOSTIC_CODE(0x00432430, nfs::ai::AIVehiclePursuit_GetSupportGoal);
NFS_BIND_CODE(0x00432450, nfs::ai::AIVehiclePursuit_WasWithinEngagementRadius);
NFS_DIAGNOSTIC_CODE(0x00432450, nfs::ai::AIVehiclePursuit_WasWithinEngagementRadius);
NFS_BIND_CODE(0x00433360, nfs::ai::AIPerpVehicle_IsHiddenFromCars);
NFS_DIAGNOSTIC_CODE(0x00433360, nfs::ai::AIPerpVehicle_IsHiddenFromCars);
NFS_BIND_CODE(0x00433370, nfs::ai::AIPerpVehicle_IsHiddenFromHelicopters);
NFS_DIAGNOSTIC_CODE(0x00433370, nfs::ai::AIPerpVehicle_IsHiddenFromHelicopters);
NFS_BIND_CODE(0x00433380, nfs::ai::AIPerpVehicle_GetPendingRepPointsNormal);
NFS_DIAGNOSTIC_CODE(0x00433380, nfs::ai::AIPerpVehicle_GetPendingRepPointsNormal);
NFS_BIND_CODE(0x00433390, nfs::ai::AIPerpVehicle_GetPendingRepPointsFromCopDestruction);
NFS_DIAGNOSTIC_CODE(0x00433390, nfs::ai::AIPerpVehicle_GetPendingRepPointsFromCopDestruction);
NFS_BIND_CODE(0x004333b0, nfs::ai::AIPerpVehicle_GetPursuitEscalationAttrib);
NFS_DIAGNOSTIC_CODE(0x004333b0, nfs::ai::AIPerpVehicle_GetPursuitEscalationAttrib);
NFS_BIND_CODE(0x004333c0, nfs::ai::AIPerpVehicle_GetPursuitLevelAttrib);
NFS_DIAGNOSTIC_CODE(0x004333c0, nfs::ai::AIPerpVehicle_GetPursuitLevelAttrib);
NFS_BIND_CODE(0x004333d0, nfs::ai::AIPerpVehicle_GetPursuitSupportAttrib);
NFS_DIAGNOSTIC_CODE(0x004333d0, nfs::ai::AIPerpVehicle_GetPursuitSupportAttrib);
NFS_BIND_CODE(0x004333e0, nfs::ai::AIPerpVehicle_GetRacerInfo);
NFS_DIAGNOSTIC_CODE(0x004333e0, nfs::ai::AIPerpVehicle_GetRacerInfo);
NFS_BIND_CODE(0x00433440, nfs::ai::AIPerpVehicle_Get911CallTime);
NFS_DIAGNOSTIC_CODE(0x00433440, nfs::ai::AIPerpVehicle_Get911CallTime);
NFS_BIND_CODE(0x004338d0, nfs::ai::AIPursuit_GetEvadeLevel);
NFS_DIAGNOSTIC_CODE(0x004338d0, nfs::ai::AIPursuit_GetEvadeLevel);
NFS_BIND_CODE(0x00433900, nfs::ai::AIPursuit_GetBackupETA);
NFS_DIAGNOSTIC_CODE(0x00433900, nfs::ai::AIPursuit_GetBackupETA);
NFS_BIND_CODE(0x00433910, nfs::ai::AIPursuit_IsPerpInSight);
NFS_DIAGNOSTIC_CODE(0x00433910, nfs::ai::AIPursuit_IsPerpInSight);
NFS_BIND_CODE(0x00433920, nfs::ai::AIPursuit_IsPursuitBailed);
NFS_DIAGNOSTIC_CODE(0x00433920, nfs::ai::AIPursuit_IsPursuitBailed);
NFS_BIND_CODE(0x00433930, nfs::ai::AIPursuit_IsCollapseActive);
NFS_DIAGNOSTIC_CODE(0x00433930, nfs::ai::AIPursuit_IsCollapseActive);
NFS_BIND_CODE(0x00433980, nfs::ai::AIPursuit_GetRoadBlock);
NFS_DIAGNOSTIC_CODE(0x00433980, nfs::ai::AIPursuit_GetRoadBlock);
NFS_BIND_CODE(0x004339c0, nfs::ai::AIPursuit_GetNumCopsDamaged);
NFS_DIAGNOSTIC_CODE(0x004339c0, nfs::ai::AIPursuit_GetNumCopsDamaged);
NFS_BIND_CODE(0x004339d0, nfs::ai::AIPursuit_GetTotalNumCopsInvolved);
NFS_DIAGNOSTIC_CODE(0x004339d0, nfs::ai::AIPursuit_GetTotalNumCopsInvolved);
NFS_BIND_CODE(0x004339f0, nfs::ai::AIPursuit_NotifyRoadblockDodged);
NFS_DIAGNOSTIC_CODE(0x004339f0, nfs::ai::AIPursuit_NotifyRoadblockDodged);
NFS_BIND_CODE(0x00433a00, nfs::ai::AIPursuit_NotifyRoadblockDeployed);
NFS_DIAGNOSTIC_CODE(0x00433a00, nfs::ai::AIPursuit_NotifyRoadblockDeployed);
NFS_BIND_CODE(0x00433a40, nfs::ai::AIPursuit_NotifyTrafficCarHit);
NFS_DIAGNOSTIC_CODE(0x00433a40, nfs::ai::AIPursuit_NotifyTrafficCarHit);
NFS_BIND_CODE(0x00433a70, nfs::ai::AIPursuit_NotifySpikeStripDeployed);
NFS_DIAGNOSTIC_CODE(0x00433a70, nfs::ai::AIPursuit_NotifySpikeStripDeployed);
NFS_BIND_CODE(0x00433aa0, nfs::ai::AIPursuit_NotifyCopCarDeployed);
NFS_DIAGNOSTIC_CODE(0x00433aa0, nfs::ai::AIPursuit_NotifyCopCarDeployed);
NFS_BIND_CODE(0x00433ab0, nfs::ai::AIPursuit_NotifySupportVehicleDeployed);
NFS_DIAGNOSTIC_CODE(0x00433ab0, nfs::ai::AIPursuit_NotifySupportVehicleDeployed);
NFS_BIND_CODE(0x00433ac0, nfs::ai::AIPursuit_GetNumRoadblocksDodged);
NFS_DIAGNOSTIC_CODE(0x00433ac0, nfs::ai::AIPursuit_GetNumRoadblocksDodged);
NFS_BIND_CODE(0x00433ad0, nfs::ai::AIPursuit_GetNumRoadblocksDeployed);
NFS_DIAGNOSTIC_CODE(0x00433ad0, nfs::ai::AIPursuit_GetNumRoadblocksDeployed);
NFS_BIND_CODE(0x00433af0, nfs::ai::AIPursuit_GetNumPropertyDamaged);
NFS_DIAGNOSTIC_CODE(0x00433af0, nfs::ai::AIPursuit_GetNumPropertyDamaged);
NFS_BIND_CODE(0x00433b00, nfs::ai::AIPursuit_GetNumTrafficCarsHit);
NFS_DIAGNOSTIC_CODE(0x00433b00, nfs::ai::AIPursuit_GetNumTrafficCarsHit);
NFS_BIND_CODE(0x00433b10, nfs::ai::AIPursuit_GetNumSpikeStripsDodged);
NFS_DIAGNOSTIC_CODE(0x00433b10, nfs::ai::AIPursuit_GetNumSpikeStripsDodged);
NFS_BIND_CODE(0x00433b20, nfs::ai::AIPursuit_GetNumSpikeStripsDeployed);
NFS_DIAGNOSTIC_CODE(0x00433b20, nfs::ai::AIPursuit_GetNumSpikeStripsDeployed);
NFS_BIND_CODE(0x00433b30, nfs::ai::AIPursuit_GetNumHeliSpikeStripDeployed);
NFS_DIAGNOSTIC_CODE(0x00433b30, nfs::ai::AIPursuit_GetNumHeliSpikeStripDeployed);
NFS_BIND_CODE(0x00433b40, nfs::ai::AIPursuit_GetNumCopCarsDeployed);
NFS_DIAGNOSTIC_CODE(0x00433b40, nfs::ai::AIPursuit_GetNumCopCarsDeployed);
NFS_BIND_CODE(0x00433b70, nfs::ai::AIPursuit_GetTimeToBackupSpawned);
NFS_DIAGNOSTIC_CODE(0x00433b70, nfs::ai::AIPursuit_GetTimeToBackupSpawned);
NFS_BIND_CODE(0x00433bd0, nfs::ai::AIPursuit_GetNumCopsInWave);
NFS_DIAGNOSTIC_CODE(0x00433bd0, nfs::ai::AIPursuit_GetNumCopsInWave);
NFS_BIND_CODE(0x00433c10, nfs::ai::AIPursuit_GetIsAJerk);
NFS_DIAGNOSTIC_CODE(0x00433c10, nfs::ai::AIPursuit_GetIsAJerk);
NFS_BIND_CODE(0x00433c20, nfs::ai::AIPursuit_GetMinDistanceToTarget);
NFS_DIAGNOSTIC_CODE(0x00433c20, nfs::ai::AIPursuit_GetMinDistanceToTarget);
NFS_BIND_CODE(0x00433c40, nfs::ai::AIPursuit_GetEnterSafehouseOnDone);
NFS_DIAGNOSTIC_CODE(0x00433c40, nfs::ai::AIPursuit_GetEnterSafehouseOnDone);
NFS_BIND_CODE(0x00433c90, nfs::ai::AIPursuit_GetNumCops);
NFS_DIAGNOSTIC_CODE(0x00433c90, nfs::ai::AIPursuit_GetNumCops);
NFS_BIND_CODE(0x00435120, nfs::ai::AIVehicleHuman_GetAiControl);
NFS_DIAGNOSTIC_CODE(0x00435120, nfs::ai::AIVehicleHuman_GetAiControl);
NFS_BIND_CODE(0x00435160, nfs::ai::AIVehicleHuman_GetWorldMomentPosition);
NFS_DIAGNOSTIC_CODE(0x00435160, nfs::ai::AIVehicleHuman_GetWorldMomentPosition);
NFS_BIND_CODE(0x00435170, nfs::ai::AIVehicleHuman_GetWorldMomentRadius);
NFS_DIAGNOSTIC_CODE(0x00435170, nfs::ai::AIVehicleHuman_GetWorldMomentRadius);
NFS_BIND_CODE(0x00435190, nfs::ai::AIVehicleHuman_GetSkill);
NFS_DIAGNOSTIC_CODE(0x00435190, nfs::ai::AIVehicleHuman_GetSkill);
NFS_BIND_CODE(0x004351a0, nfs::ai::AIVehicleHuman_IsFacingWrongWay);
NFS_DIAGNOSTIC_CODE(0x004351a0, nfs::ai::AIVehicleHuman_IsFacingWrongWay);
NFS_BIND_CODE(0x00438230, nfs::ai::PursuitFormation_Update);
NFS_DIAGNOSTIC_CODE(0x00438230, nfs::ai::PursuitFormation_Update);
NFS_BIND_CODE(0x00438240, nfs::ai::PursuitFormation_GetFinisherTolerance);
NFS_DIAGNOSTIC_CODE(0x00438240, nfs::ai::PursuitFormation_GetFinisherTolerance);
NFS_BIND_CODE(0x00438250, nfs::ai::PursuitFormation_GetFinisherTime);
NFS_DIAGNOSTIC_CODE(0x00438250, nfs::ai::PursuitFormation_GetFinisherTime);
NFS_BIND_CODE(0x00438260, nfs::ai::PursuitFormation_GetTimeToFinisher);
NFS_DIAGNOSTIC_CODE(0x00438260, nfs::ai::PursuitFormation_GetTimeToFinisher);
NFS_BIND_CODE(0x0043f720, nfs::ai::RollingBlockFormation_GetFinisherTime);
NFS_DIAGNOSTIC_CODE(0x0043f720, nfs::ai::RollingBlockFormation_GetFinisherTime);
NFS_BIND_CODE(0x0043fff0, nfs::ai::PitFormation_GetTimeToFinisher);
NFS_DIAGNOSTIC_CODE(0x0043fff0, nfs::ai::PitFormation_GetTimeToFinisher);
NFS_BIND_CODE(0x00440000, nfs::ai::PitFormation_GetFinisherTolerance);
NFS_DIAGNOSTIC_CODE(0x00440000, nfs::ai::PitFormation_GetFinisherTolerance);
