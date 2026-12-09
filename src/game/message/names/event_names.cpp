#include "game/message/names/event_names.h"

#include "core/hook.h"
#include "game/anim/original_data/objects.h"
#include "game/audio/original_data/objects.h"
#include "game/frontend/original_data/objects.h"
#include "game/init/original_data/objects.h"
#include "game/message/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

extern const char introRaceEventName[16] __asm__("introRaceEventName");

namespace nfs::message::event_names {

// Each native virtual returns its descriptor string in EAX and reads no self.
const char* E911Call() { return ::nfs::copy::rdata_008A6708.field_00; }
const char* EAccelerate() { return ::nfs::copy::rdata_008A671C.field_00; }
const char* EAddSMS() { return ::nfs::copy::rdata_008A6730; }
const char* EAIEngineRev() { return ::nfs::copy::rdata_008A67A4.field_00; }
const char* EAudioRigidBodyTest() { return ::nfs::copy::rdata_008A67BC.field_00; }
const char* EAudioSmackableTest() { return ::nfs::copy::rdata_008A67D8; }
const char* EAudioWorldTest() { return ::nfs::copy::rdata_008A6810.field_00; }
const char* EAutoSave() { return ::nfs::copy::rdata_008A6828.field_00; }
const char* EAwardUpgrade() { return ::nfs::copy::rdata_008A6834.field_00; }
const char* EBailPursuit() { return ::nfs::copy::rdata_008A684C.field_00; }
const char* EBecomeAiCar() { return ::nfs::copy::rdata_008A6864.field_00; }
const char* EBecomePlayerCar() { return ::nfs::copy::rdata_008A687C.field_00; }
const char* EBecomePursuitCar() { return ::nfs::copy::rdata_008A6898.field_00; }
const char* EBreakerStopCops() { return ::nfs::copy::rdata_008A68D4.field_00; }
const char* ECameraPhotoFinish() { return ::nfs::copy::rdata_008A68F0.field_00; }
const char* ECameraShake() { return ::nfs::copy::rdata_008A690C.field_00; }
const char* ECellCall() { return ::nfs::copy::rdata_008A6924.field_00; }
const char* EChangeState() { return ::nfs::copy::rdata_008A6948.field_00; }
const char* ECinematicMoment() { return ::nfs::copy::rdata_008A6960.field_00; }
const char* ECollision() { return ::nfs::copy::rdata_008A697C.field_00; }
const char* ECommitAudioAssets() { return ::nfs::copy::rdata_008A6990.field_00; }
const char* ECommitRenderAssets() { return ::nfs::copy::rdata_008A69AC.field_00; }
const char* EDamageLights() { return ::nfs::copy::rdata_008A69C8.field_00; }
const char* EDDaySpeech() { return ::nfs::copy::rdata_008A69E0; }
const char* EDebugPrint() { return ::nfs::copy::rdata_008A69EC; }
const char* EDebugScreenMessage() { return ::nfs::copy::rdata_008A69F8.field_00; }
const char* EDeliverMessage() { return ::nfs::copy::rdata_008A6A14.field_00; }
const char* EDestroyVehicle() { return ::nfs::copy::rdata_008A6A2C.field_00; }
const char* EDisablePursuitVehicle() { return ::nfs::copy::rdata_008A6A44.field_00; }
const char* EDisableTrigger() { return ::nfs::copy::rdata_008A6A64.field_00; }
const char* EDispIntroRace() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<const char*>(NFS_AT(rdata_008A6A7C));
#else
    return introRaceEventName;
#endif
}
const char* EDynamicRegion() { return ::nfs::copy::rdata_008A6A94.field_00; }
const char* EEnableAIPhysics() { return ::nfs::copy::rdata_008A6AAC.field_00; }
const char* EEnableCollisionElement() { return ::nfs::copy::rdata_008A6AC8.field_00; }
const char* EEnableModeling() { return ::nfs::copy::rdata_008A6AE8.field_00; }
const char* EEnableTrigger() { return ::nfs::copy::rdata_008A6B00.field_00; }
const char* EEndCarStop() { return ::nfs::copy::rdata_008A6B18; }
const char* EEnterBin() { return ::nfs::copy::rdata_008A6B64.field_00; }
const char* EEnterEngagableTrigger() { return ::nfs::copy::rdata_008A6B78.field_00; }
const char* EExitEngagableTrigger() { return ::nfs::copy::rdata_008A6B98.field_00; }
const char* EFadeScreenNoLoadingBarOff() { return ::nfs::copy::rdata_008A6BB8.field_00; }
const char* EFadeScreenNoLoadingBarOn() { return ::nfs::copy::rdata_008A6BDC.field_00; }
const char* EFadeScreenOff() { return ::nfs::copy::rdata_008A6C3C.field_00; }
const char* EFadeScreenOn() { return ::nfs::copy::rdata_008A6C4C.field_00; }
const char* EForceCarStop() { return ::nfs::copy::rdata_008A6CB4.field_00; }
const char* EGPSFinished() { return ::nfs::copy::rdata_008A6CCC.field_00; }
const char* EGPSLost() { return ::nfs::copy::rdata_008A6CE4.field_00; }
const char* EGTriggerInternal() { return ::nfs::copy::rdata_008A6CF0.field_00; }
const char* EHideObject() { return ::nfs::copy::rdata_008A6D0C.field_00; }
const char* EHidePart() { return ::nfs::copy::rdata_008A6D20.field_00; }
const char* EHideRaceOverMessage() { return ::nfs::copy::rdata_008A6D2C.field_00; }
const char* EJumpToStrategyFlow() { return ::nfs::copy::rdata_008A6D90.field_00; }
const char* EKillJoint() { return ::nfs::copy::rdata_008A6DAC.field_00; }
const char* EKillObject() { return ::nfs::copy::rdata_008A6DC0.field_00; }
const char* EKnockoutRacer() { return ::nfs::copy::rdata_008A6DD4.field_00; }
const char* ELoadingScreenOff() { return ::nfs::copy::rdata_008A6DEC.field_00; }
const char* ELoadingScreenOn() { return ::nfs::copy::rdata_008A6E00.field_00; }
const char* ELoadLost() { return ::nfs::copy::rdata_008A6E1C.field_00; }
const char* EMissShift() { return ::nfs::copy::rdata_008A6E30.field_00; }
const char* EMomentStrm() { return ::nfs::copy::rdata_008A6E64.field_00; }
const char* ENISAeroDynamics() { return ::nfs::copy::rdata_008A6E78.field_00; }
const char* ENISBrakelock() { return ::nfs::copy::rdata_008A6E8C.field_00; }
const char* ENISBurnout() { return ::nfs::copy::rdata_008A6E9C; }
const char* ENISCarDamageReset() { return ::nfs::copy::rdata_008A6EA8.field_00; }
const char* ENISCarPitch() { return ::nfs::copy::rdata_008A6EBC.field_00; }
const char* ENISCarRoll() { return ::nfs::copy::rdata_008A6ECC; }
const char* ENISCarShake() { return ::nfs::copy::rdata_008A6ED8.field_00; }
const char* ENISConstraint() { return ::nfs::copy::rdata_008A6EE8.field_00; }
const char* ENISCopCarDoors() { return ::nfs::copy::rdata_008A6F00.field_00; }
const char* ENISCopLights() { return ::nfs::copy::rdata_008A6F18.field_00; }
const char* ENISDetach() { return ::nfs::copy::rdata_008A6F30.field_00; }
const char* ENISDetail() { return ::nfs::copy::rdata_008A6F44.field_00; }
const char* ENISFakeFar() { return ::nfs::copy::rdata_008A6F58; }
const char* ENISFreeze() { return ::nfs::copy::rdata_008A6F64.field_00; }
const char* ENISHideCharacter() { return ::nfs::copy::rdata_008A6F70.field_00; }
const char* ENISLights() { return ::nfs::copy::rdata_008A6F84.field_00; }
const char* ENISMotionBlur() { return ::nfs::copy::rdata_008A6F98.field_00; }
const char* ENISNeutralRev() { return ::nfs::copy::rdata_008A6FA8.field_00; }
const char* ENISNitro() { return ::nfs::copy::rdata_008A6FB8.field_00; }
const char* ENISNukeSmack() { return ::nfs::copy::rdata_008A6FCC.field_00; }
const char* ENISOverlayMessage() { return ::nfs::copy::rdata_008A6FE4.field_00; }
const char* ENISPixelate() { return ::nfs::copy::rdata_008A7000.field_00; }
const char* ENISPlayEffect() { return ::nfs::copy::rdata_008A7018.field_00; }
const char* ENISRain() { return ::nfs::copy::rdata_008A7030.field_00; }
const char* ENISReattach() { return ::nfs::copy::rdata_008A7044.field_00; }
const char* ENISRoadNoise() { return ::nfs::copy::rdata_008A705C.field_00; }
const char* ENISScreenFlash() { return ::nfs::copy::rdata_008A7074; }
const char* ENISSteering() { return ::nfs::copy::rdata_008A7084.field_00; }
const char* ENISStopEffects() { return ::nfs::copy::rdata_008A709C.field_00; }
const char* ENISTimeOfDay() { return ::nfs::copy::rdata_008A70B4.field_00; }
const char* ENISVisualLook() { return ::nfs::copy::rdata_008A70CC.field_00; }
const char* ENISWolrdGeometry() { return ::nfs::copy::rdata_008A70DC.field_00; }
const char* ENISWorldAnimTrigger() { return ::nfs::copy::rdata_008A70F8.field_00; }
const char* EPause() { return ::nfs::copy::rdata_008A7118.field_00; }
const char* EPerfectLaunch() { return ::nfs::copy::rdata_008A7128.field_00; }
const char* EPerfectShift() { return ::nfs::copy::rdata_008A7140.field_00; }
const char* EPlayEndNIS() { return ::nfs::copy::rdata_008A7150.field_00; }
const char* EPlayerAirborne() { return ::nfs::copy::rdata_008A7164.field_00; }
const char* EPlayerShift() { return ::nfs::copy::rdata_008A717C.field_00; }
const char* EPlayerTriggeredNOS() { return ::nfs::copy::rdata_008A7194.field_00; }
const char* EPlayObjectEffect() { return ::nfs::copy::rdata_008A71B0.field_00; }
const char* EPlayRaceMovie() { return ::nfs::copy::rdata_008A71C4.field_00; }
const char* EPlayRaceNIS() { return ::nfs::copy::rdata_008A71D4.field_00; }
const char* EProcessAreaStimulus() { return ::nfs::copy::rdata_008A71EC.field_00; }
const char* EProcessStimulus() { return ::nfs::copy::rdata_008A720C.field_00; }
const char* EQuitDemo() { return ::nfs::copy::rdata_008A7230.field_00; }
const char* EQuitToFE() { return ::nfs::copy::rdata_008A7244.field_00; }
const char* ERaceSheetOff() { return ::nfs::copy::rdata_008A7258.field_00; }
const char* ERaceSheetOn() { return ::nfs::copy::rdata_008A7270.field_00; }
const char* ERandomExplosion() { return ::nfs::copy::rdata_008A72B4.field_00; }
const char* EReloadGame() { return ::nfs::copy::rdata_008A72D0.field_00; }
const char* EReloadHud() { return ::nfs::copy::rdata_008A72E4.field_00; }
const char* EReportInfraction() { return ::nfs::copy::rdata_008A7300.field_00; }
const char* EReportMilestoneAtStake() { return ::nfs::copy::rdata_008A7314.field_00; }
const char* ERequestEventInfoDialog() { return ::nfs::copy::rdata_008A7334.field_00; }
const char* EResetPlayerCar() { return ::nfs::copy::rdata_008A7354.field_00; }
const char* EResetProps() { return ::nfs::copy::rdata_008A736C.field_00; }
const char* EResetSequencer() { return ::nfs::copy::rdata_008A7380.field_00; }
const char* EResetSystem() { return ::nfs::copy::rdata_008A7398.field_00; }
const char* ERestartRace() { return ::nfs::copy::rdata_008A73B8.field_00; }
const char* EScheduleEvent() { return ::nfs::copy::rdata_008A73D0.field_00; }
const char* EScheduleEventUpdate() { return ::nfs::copy::rdata_008A73E8.field_00; }
const char* ESetCopAutoSpawnMode() { return ::nfs::copy::rdata_008A7418.field_00; }
const char* ESetPlayerCarReset() { return ::nfs::copy::rdata_008A7438.field_00; }
const char* ESetPlayerCollisionCache() { return ::nfs::copy::rdata_008A7454.field_00; }
const char* ESetSimRate() { return ::nfs::copy::rdata_008A7478.field_00; }
const char* EShockObject() { return ::nfs::copy::rdata_008A748C.field_00; }
const char* EShowMarketingScreen() { return ::nfs::copy::rdata_008A74B4.field_00; }
const char* EShowMessageScreen() { return ::nfs::copy::rdata_008A74D4.field_00; }
const char* EShowMilestones() { return ::nfs::copy::rdata_008A74E8.field_00; }
const char* EShowRaceCountdown() { return ::nfs::copy::rdata_008A7500.field_00; }
const char* EShowRaceOverMessage() { return ::nfs::copy::rdata_008A751C.field_00; }
const char* EShowResults() { return ::nfs::copy::rdata_008A7544.field_00; }
const char* EShowSMS() { return ::nfs::copy::rdata_008A7554.field_00; }
const char* EShowTimeExtension() { return ::nfs::copy::rdata_008A7568.field_00; }
const char* ESimulate() { return ::nfs::copy::rdata_008A7584.field_00; }
const char* ESndGameState() { return ::nfs::copy::rdata_008A7598.field_00; }
const char* ESpawnExplosion() { return ::nfs::copy::rdata_008A75B0.field_00; }
const char* ESpawnFragment() { return ::nfs::copy::rdata_008A75C8.field_00; }
const char* ESpawnSmackable() { return ::nfs::copy::rdata_008A75D8.field_00; }
const char* EStopObjectEffect() { return ::nfs::copy::rdata_008A75F0.field_00; }
const char* EStopObjectEffects() { return ::nfs::copy::rdata_008A760C.field_00; }
const char* ETerminateMusic() { return ::nfs::copy::rdata_008A763C.field_00; }
const char* ETips() { return ::nfs::copy::rdata_008A7654.field_00; }
const char* ETireBlown() { return ::nfs::copy::rdata_008A7664.field_00; }
const char* ETirePunctured() { return ::nfs::copy::rdata_008A7678.field_00; }
const char* ETriggerMomentNIS() { return ::nfs::copy::rdata_008A7690.field_00; }
const char* ETuneVehicle() { return ::nfs::copy::rdata_008A76AC.field_00; }
const char* EUnPause() { return ::nfs::copy::rdata_008A76C4.field_00; }
const char* EVehicleDestroyed() { return ::nfs::copy::rdata_008A76D8.field_00; }
const char* EVehicleReset() { return ::nfs::copy::rdata_008A76F4.field_00; }
const char* EWakeObject() { return ::nfs::copy::rdata_008A770C.field_00; }
const char* EWorldMapOff() { return ::nfs::copy::rdata_008A7720.field_00; }
const char* EWorldMapOn() { return ::nfs::copy::rdata_008A7738; }

}  // namespace nfs::message::event_names

NFS_BIND_CODE(0x0061ff40, nfs::message::event_names::E911Call);
NFS_DIAGNOSTIC_CODE(0x0061ff40, nfs::message::event_names::E911Call);
NFS_BIND_CODE(0x00620230, nfs::message::event_names::EAccelerate);
NFS_DIAGNOSTIC_CODE(0x00620230, nfs::message::event_names::EAccelerate);
NFS_BIND_CODE(0x006202f0, nfs::message::event_names::EAddSMS);
NFS_DIAGNOSTIC_CODE(0x006202f0, nfs::message::event_names::EAddSMS);
NFS_BIND_CODE(0x00620570, nfs::message::event_names::EAIEngineRev);
NFS_DIAGNOSTIC_CODE(0x00620570, nfs::message::event_names::EAIEngineRev);
NFS_BIND_CODE(0x006205b0, nfs::message::event_names::EAudioRigidBodyTest);
NFS_DIAGNOSTIC_CODE(0x006205b0, nfs::message::event_names::EAudioRigidBodyTest);
NFS_BIND_CODE(0x006205f0, nfs::message::event_names::EAudioSmackableTest);
NFS_DIAGNOSTIC_CODE(0x006205f0, nfs::message::event_names::EAudioSmackableTest);
NFS_BIND_CODE(0x006208d0, nfs::message::event_names::EAudioWorldTest);
NFS_DIAGNOSTIC_CODE(0x006208d0, nfs::message::event_names::EAudioWorldTest);
NFS_BIND_CODE(0x00620990, nfs::message::event_names::EAutoSave);
NFS_DIAGNOSTIC_CODE(0x00620990, nfs::message::event_names::EAutoSave);
NFS_BIND_CODE(0x006209c0, nfs::message::event_names::EAwardUpgrade);
NFS_DIAGNOSTIC_CODE(0x006209c0, nfs::message::event_names::EAwardUpgrade);
NFS_BIND_CODE(0x00620a00, nfs::message::event_names::EBailPursuit);
NFS_DIAGNOSTIC_CODE(0x00620a00, nfs::message::event_names::EBailPursuit);
NFS_BIND_CODE(0x00620a30, nfs::message::event_names::EBecomeAiCar);
NFS_DIAGNOSTIC_CODE(0x00620a30, nfs::message::event_names::EBecomeAiCar);
NFS_BIND_CODE(0x00620a60, nfs::message::event_names::EBecomePlayerCar);
NFS_DIAGNOSTIC_CODE(0x00620a60, nfs::message::event_names::EBecomePlayerCar);
NFS_BIND_CODE(0x00620ca0, nfs::message::event_names::EBecomePursuitCar);
NFS_DIAGNOSTIC_CODE(0x00620ca0, nfs::message::event_names::EBecomePursuitCar);
NFS_BIND_CODE(0x00620ee0, nfs::message::event_names::EBreakerStopCops);
NFS_DIAGNOSTIC_CODE(0x00620ee0, nfs::message::event_names::EBreakerStopCops);
NFS_BIND_CODE(0x00620f30, nfs::message::event_names::ECameraPhotoFinish);
NFS_DIAGNOSTIC_CODE(0x00620f30, nfs::message::event_names::ECameraPhotoFinish);
NFS_BIND_CODE(0x00620f60, nfs::message::event_names::ECameraShake);
NFS_DIAGNOSTIC_CODE(0x00620f60, nfs::message::event_names::ECameraShake);
NFS_BIND_CODE(0x00620fa0, nfs::message::event_names::ECellCall);
NFS_DIAGNOSTIC_CODE(0x00620fa0, nfs::message::event_names::ECellCall);
NFS_BIND_CODE(0x00621110, nfs::message::event_names::EChangeState);
NFS_DIAGNOSTIC_CODE(0x00621110, nfs::message::event_names::EChangeState);
NFS_BIND_CODE(0x00621150, nfs::message::event_names::ECinematicMoment);
NFS_DIAGNOSTIC_CODE(0x00621150, nfs::message::event_names::ECinematicMoment);
NFS_BIND_CODE(0x00621200, nfs::message::event_names::ECollision);
NFS_DIAGNOSTIC_CODE(0x00621200, nfs::message::event_names::ECollision);
NFS_BIND_CODE(0x00621270, nfs::message::event_names::ECommitAudioAssets);
NFS_DIAGNOSTIC_CODE(0x00621270, nfs::message::event_names::ECommitAudioAssets);
NFS_BIND_CODE(0x006212e0, nfs::message::event_names::ECommitRenderAssets);
NFS_DIAGNOSTIC_CODE(0x006212e0, nfs::message::event_names::ECommitRenderAssets);
NFS_BIND_CODE(0x00621310, nfs::message::event_names::EDamageLights);
NFS_DIAGNOSTIC_CODE(0x00621310, nfs::message::event_names::EDamageLights);
NFS_BIND_CODE(0x00621390, nfs::message::event_names::EDDaySpeech);
NFS_DIAGNOSTIC_CODE(0x00621390, nfs::message::event_names::EDDaySpeech);
NFS_BIND_CODE(0x006213c0, nfs::message::event_names::EDebugPrint);
NFS_DIAGNOSTIC_CODE(0x006213c0, nfs::message::event_names::EDebugPrint);
NFS_BIND_CODE(0x00621430, nfs::message::event_names::EDebugScreenMessage);
NFS_DIAGNOSTIC_CODE(0x00621430, nfs::message::event_names::EDebugScreenMessage);
NFS_BIND_CODE(0x006214e0, nfs::message::event_names::EDeliverMessage);
NFS_DIAGNOSTIC_CODE(0x006214e0, nfs::message::event_names::EDeliverMessage);
NFS_BIND_CODE(0x00621510, nfs::message::event_names::EDestroyVehicle);
NFS_DIAGNOSTIC_CODE(0x00621510, nfs::message::event_names::EDestroyVehicle);
NFS_BIND_CODE(0x00621550, nfs::message::event_names::EDisablePursuitVehicle);
NFS_DIAGNOSTIC_CODE(0x00621550, nfs::message::event_names::EDisablePursuitVehicle);
NFS_BIND_CODE(0x006215b0, nfs::message::event_names::EDisableTrigger);
NFS_DIAGNOSTIC_CODE(0x006215b0, nfs::message::event_names::EDisableTrigger);
NFS_BIND_CODE(0x00621670, nfs::message::event_names::EDispIntroRace);
NFS_DIAGNOSTIC_CODE(0x00621670, nfs::message::event_names::EDispIntroRace);
NFS_BIND_CODE(0x006217c0, nfs::message::event_names::EDynamicRegion);
NFS_DIAGNOSTIC_CODE(0x006217c0, nfs::message::event_names::EDynamicRegion);
NFS_BIND_CODE(0x00621810, nfs::message::event_names::EEnableAIPhysics);
NFS_DIAGNOSTIC_CODE(0x00621810, nfs::message::event_names::EEnableAIPhysics);
NFS_BIND_CODE(0x00621870, nfs::message::event_names::EEnableCollisionElement);
NFS_DIAGNOSTIC_CODE(0x00621870, nfs::message::event_names::EEnableCollisionElement);
NFS_BIND_CODE(0x006218f0, nfs::message::event_names::EEnableModeling);
NFS_DIAGNOSTIC_CODE(0x006218f0, nfs::message::event_names::EEnableModeling);
NFS_BIND_CODE(0x00621950, nfs::message::event_names::EEnableTrigger);
NFS_DIAGNOSTIC_CODE(0x00621950, nfs::message::event_names::EEnableTrigger);
NFS_BIND_CODE(0x006219d0, nfs::message::event_names::EEndCarStop);
NFS_DIAGNOSTIC_CODE(0x006219d0, nfs::message::event_names::EEndCarStop);
NFS_BIND_CODE(0x00621ba0, nfs::message::event_names::EEnterBin);
NFS_DIAGNOSTIC_CODE(0x00621ba0, nfs::message::event_names::EEnterBin);
NFS_BIND_CODE(0x00621be0, nfs::message::event_names::EEnterEngagableTrigger);
NFS_DIAGNOSTIC_CODE(0x00621be0, nfs::message::event_names::EEnterEngagableTrigger);
NFS_BIND_CODE(0x00621c60, nfs::message::event_names::EExitEngagableTrigger);
NFS_DIAGNOSTIC_CODE(0x00621c60, nfs::message::event_names::EExitEngagableTrigger);
NFS_BIND_CODE(0x00621d40, nfs::message::event_names::EFadeScreenNoLoadingBarOff);
NFS_DIAGNOSTIC_CODE(0x00621d40, nfs::message::event_names::EFadeScreenNoLoadingBarOff);
NFS_BIND_CODE(0x00621df0, nfs::message::event_names::EFadeScreenNoLoadingBarOn);
NFS_DIAGNOSTIC_CODE(0x00621df0, nfs::message::event_names::EFadeScreenNoLoadingBarOn);
NFS_BIND_CODE(0x00621ee0, nfs::message::event_names::EFadeScreenOff);
NFS_DIAGNOSTIC_CODE(0x00621ee0, nfs::message::event_names::EFadeScreenOff);
NFS_BIND_CODE(0x00621f00, nfs::message::event_names::EFadeScreenOn);
NFS_DIAGNOSTIC_CODE(0x00621f00, nfs::message::event_names::EFadeScreenOn);
NFS_BIND_CODE(0x006222c0, nfs::message::event_names::EForceCarStop);
NFS_DIAGNOSTIC_CODE(0x006222c0, nfs::message::event_names::EForceCarStop);
NFS_BIND_CODE(0x00622300, nfs::message::event_names::EGPSFinished);
NFS_DIAGNOSTIC_CODE(0x00622300, nfs::message::event_names::EGPSFinished);
NFS_BIND_CODE(0x00622320, nfs::message::event_names::EGPSLost);
NFS_DIAGNOSTIC_CODE(0x00622320, nfs::message::event_names::EGPSLost);
NFS_BIND_CODE(0x00622340, nfs::message::event_names::EGTriggerInternal);
NFS_DIAGNOSTIC_CODE(0x00622340, nfs::message::event_names::EGTriggerInternal);
NFS_BIND_CODE(0x00622390, nfs::message::event_names::EHideObject);
NFS_DIAGNOSTIC_CODE(0x00622390, nfs::message::event_names::EHideObject);
NFS_BIND_CODE(0x006223d0, nfs::message::event_names::EHidePart);
NFS_DIAGNOSTIC_CODE(0x006223d0, nfs::message::event_names::EHidePart);
NFS_BIND_CODE(0x00622400, nfs::message::event_names::EHideRaceOverMessage);
NFS_DIAGNOSTIC_CODE(0x00622400, nfs::message::event_names::EHideRaceOverMessage);
NFS_BIND_CODE(0x00622520, nfs::message::event_names::EJumpToStrategyFlow);
NFS_DIAGNOSTIC_CODE(0x00622520, nfs::message::event_names::EJumpToStrategyFlow);
NFS_BIND_CODE(0x00622570, nfs::message::event_names::EKillJoint);
NFS_DIAGNOSTIC_CODE(0x00622570, nfs::message::event_names::EKillJoint);
NFS_BIND_CODE(0x006225b0, nfs::message::event_names::EKillObject);
NFS_DIAGNOSTIC_CODE(0x006225b0, nfs::message::event_names::EKillObject);
NFS_BIND_CODE(0x006225f0, nfs::message::event_names::EKnockoutRacer);
NFS_DIAGNOSTIC_CODE(0x006225f0, nfs::message::event_names::EKnockoutRacer);
NFS_BIND_CODE(0x00622670, nfs::message::event_names::ELoadingScreenOff);
NFS_DIAGNOSTIC_CODE(0x00622670, nfs::message::event_names::ELoadingScreenOff);
NFS_BIND_CODE(0x006226a0, nfs::message::event_names::ELoadingScreenOn);
NFS_DIAGNOSTIC_CODE(0x006226a0, nfs::message::event_names::ELoadingScreenOn);
NFS_BIND_CODE(0x006226d0, nfs::message::event_names::ELoadLost);
NFS_DIAGNOSTIC_CODE(0x006226d0, nfs::message::event_names::ELoadLost);
NFS_BIND_CODE(0x00622710, nfs::message::event_names::EMissShift);
NFS_DIAGNOSTIC_CODE(0x00622710, nfs::message::event_names::EMissShift);
NFS_BIND_CODE(0x00622950, nfs::message::event_names::EMomentStrm);
NFS_DIAGNOSTIC_CODE(0x00622950, nfs::message::event_names::EMomentStrm);
NFS_BIND_CODE(0x006229f0, nfs::message::event_names::ENISAeroDynamics);
NFS_DIAGNOSTIC_CODE(0x006229f0, nfs::message::event_names::ENISAeroDynamics);
NFS_BIND_CODE(0x00622a20, nfs::message::event_names::ENISBrakelock);
NFS_DIAGNOSTIC_CODE(0x00622a20, nfs::message::event_names::ENISBrakelock);
NFS_BIND_CODE(0x00622a50, nfs::message::event_names::ENISBurnout);
NFS_DIAGNOSTIC_CODE(0x00622a50, nfs::message::event_names::ENISBurnout);
NFS_BIND_CODE(0x00622a80, nfs::message::event_names::ENISCarDamageReset);
NFS_DIAGNOSTIC_CODE(0x00622a80, nfs::message::event_names::ENISCarDamageReset);
NFS_BIND_CODE(0x00622ab0, nfs::message::event_names::ENISCarPitch);
NFS_DIAGNOSTIC_CODE(0x00622ab0, nfs::message::event_names::ENISCarPitch);
NFS_BIND_CODE(0x00622ae0, nfs::message::event_names::ENISCarRoll);
NFS_DIAGNOSTIC_CODE(0x00622ae0, nfs::message::event_names::ENISCarRoll);
NFS_BIND_CODE(0x00622b10, nfs::message::event_names::ENISCarShake);
NFS_DIAGNOSTIC_CODE(0x00622b10, nfs::message::event_names::ENISCarShake);
NFS_BIND_CODE(0x00622b40, nfs::message::event_names::ENISConstraint);
NFS_DIAGNOSTIC_CODE(0x00622b40, nfs::message::event_names::ENISConstraint);
NFS_BIND_CODE(0x00622c00, nfs::message::event_names::ENISCopCarDoors);
NFS_DIAGNOSTIC_CODE(0x00622c00, nfs::message::event_names::ENISCopCarDoors);
NFS_BIND_CODE(0x00622ca0, nfs::message::event_names::ENISCopLights);
NFS_DIAGNOSTIC_CODE(0x00622ca0, nfs::message::event_names::ENISCopLights);
NFS_BIND_CODE(0x00622ce0, nfs::message::event_names::ENISDetach);
NFS_DIAGNOSTIC_CODE(0x00622ce0, nfs::message::event_names::ENISDetach);
NFS_BIND_CODE(0x00622da0, nfs::message::event_names::ENISDetail);
NFS_DIAGNOSTIC_CODE(0x00622da0, nfs::message::event_names::ENISDetail);
NFS_BIND_CODE(0x00622df0, nfs::message::event_names::ENISFakeFar);
NFS_DIAGNOSTIC_CODE(0x00622df0, nfs::message::event_names::ENISFakeFar);
NFS_BIND_CODE(0x00622e20, nfs::message::event_names::ENISFreeze);
NFS_DIAGNOSTIC_CODE(0x00622e20, nfs::message::event_names::ENISFreeze);
NFS_BIND_CODE(0x00622e50, nfs::message::event_names::ENISHideCharacter);
NFS_DIAGNOSTIC_CODE(0x00622e50, nfs::message::event_names::ENISHideCharacter);
NFS_BIND_CODE(0x00622ec0, nfs::message::event_names::ENISLights);
NFS_DIAGNOSTIC_CODE(0x00622ec0, nfs::message::event_names::ENISLights);
NFS_BIND_CODE(0x00622f20, nfs::message::event_names::ENISMotionBlur);
NFS_DIAGNOSTIC_CODE(0x00622f20, nfs::message::event_names::ENISMotionBlur);
NFS_BIND_CODE(0x00622f50, nfs::message::event_names::ENISNeutralRev);
NFS_DIAGNOSTIC_CODE(0x00622f50, nfs::message::event_names::ENISNeutralRev);
NFS_BIND_CODE(0x00622f80, nfs::message::event_names::ENISNitro);
NFS_DIAGNOSTIC_CODE(0x00622f80, nfs::message::event_names::ENISNitro);
NFS_BIND_CODE(0x00623040, nfs::message::event_names::ENISNukeSmack);
NFS_DIAGNOSTIC_CODE(0x00623040, nfs::message::event_names::ENISNukeSmack);
NFS_BIND_CODE(0x00623130, nfs::message::event_names::ENISOverlayMessage);
NFS_DIAGNOSTIC_CODE(0x00623130, nfs::message::event_names::ENISOverlayMessage);
NFS_BIND_CODE(0x00623250, nfs::message::event_names::ENISPixelate);
NFS_DIAGNOSTIC_CODE(0x00623250, nfs::message::event_names::ENISPixelate);
NFS_BIND_CODE(0x00623370, nfs::message::event_names::ENISPlayEffect);
NFS_DIAGNOSTIC_CODE(0x00623370, nfs::message::event_names::ENISPlayEffect);
NFS_BIND_CODE(0x00623450, nfs::message::event_names::ENISRain);
NFS_DIAGNOSTIC_CODE(0x00623450, nfs::message::event_names::ENISRain);
NFS_BIND_CODE(0x00623490, nfs::message::event_names::ENISReattach);
NFS_DIAGNOSTIC_CODE(0x00623490, nfs::message::event_names::ENISReattach);
NFS_BIND_CODE(0x006234e0, nfs::message::event_names::ENISRoadNoise);
NFS_DIAGNOSTIC_CODE(0x006234e0, nfs::message::event_names::ENISRoadNoise);
NFS_BIND_CODE(0x00623580, nfs::message::event_names::ENISScreenFlash);
NFS_DIAGNOSTIC_CODE(0x00623580, nfs::message::event_names::ENISScreenFlash);
NFS_BIND_CODE(0x006235b0, nfs::message::event_names::ENISSteering);
NFS_DIAGNOSTIC_CODE(0x006235b0, nfs::message::event_names::ENISSteering);
NFS_BIND_CODE(0x00623640, nfs::message::event_names::ENISStopEffects);
NFS_DIAGNOSTIC_CODE(0x00623640, nfs::message::event_names::ENISStopEffects);
NFS_BIND_CODE(0x006236a0, nfs::message::event_names::ENISTimeOfDay);
NFS_DIAGNOSTIC_CODE(0x006236a0, nfs::message::event_names::ENISTimeOfDay);
NFS_BIND_CODE(0x00623870, nfs::message::event_names::ENISVisualLook);
NFS_DIAGNOSTIC_CODE(0x00623870, nfs::message::event_names::ENISVisualLook);
NFS_BIND_CODE(0x006238a0, nfs::message::event_names::ENISWolrdGeometry);
NFS_DIAGNOSTIC_CODE(0x006238a0, nfs::message::event_names::ENISWolrdGeometry);
NFS_BIND_CODE(0x00623a30, nfs::message::event_names::ENISWorldAnimTrigger);
NFS_DIAGNOSTIC_CODE(0x00623a30, nfs::message::event_names::ENISWorldAnimTrigger);
NFS_BIND_CODE(0x00623ac0, nfs::message::event_names::EPause);
NFS_DIAGNOSTIC_CODE(0x00623ac0, nfs::message::event_names::EPause);
NFS_BIND_CODE(0x00623af0, nfs::message::event_names::EPerfectLaunch);
NFS_DIAGNOSTIC_CODE(0x00623af0, nfs::message::event_names::EPerfectLaunch);
NFS_BIND_CODE(0x00623b20, nfs::message::event_names::EPerfectShift);
NFS_DIAGNOSTIC_CODE(0x00623b20, nfs::message::event_names::EPerfectShift);
NFS_BIND_CODE(0x00623b30, nfs::message::event_names::EPlayEndNIS);
NFS_DIAGNOSTIC_CODE(0x00623b30, nfs::message::event_names::EPlayEndNIS);
NFS_BIND_CODE(0x00623bb0, nfs::message::event_names::EPlayerAirborne);
NFS_DIAGNOSTIC_CODE(0x00623bb0, nfs::message::event_names::EPlayerAirborne);
NFS_BIND_CODE(0x00623c00, nfs::message::event_names::EPlayerShift);
NFS_DIAGNOSTIC_CODE(0x00623c00, nfs::message::event_names::EPlayerShift);
NFS_BIND_CODE(0x00623c30, nfs::message::event_names::EPlayerTriggeredNOS);
NFS_DIAGNOSTIC_CODE(0x00623c30, nfs::message::event_names::EPlayerTriggeredNOS);
NFS_BIND_CODE(0x00623cb0, nfs::message::event_names::EPlayObjectEffect);
NFS_DIAGNOSTIC_CODE(0x00623cb0, nfs::message::event_names::EPlayObjectEffect);
NFS_BIND_CODE(0x00623d30, nfs::message::event_names::EPlayRaceMovie);
NFS_DIAGNOSTIC_CODE(0x00623d30, nfs::message::event_names::EPlayRaceMovie);
NFS_BIND_CODE(0x00623da0, nfs::message::event_names::EPlayRaceNIS);
NFS_DIAGNOSTIC_CODE(0x00623da0, nfs::message::event_names::EPlayRaceNIS);
NFS_BIND_CODE(0x00623ec0, nfs::message::event_names::EProcessAreaStimulus);
NFS_DIAGNOSTIC_CODE(0x00623ec0, nfs::message::event_names::EProcessAreaStimulus);
NFS_BIND_CODE(0x00623f20, nfs::message::event_names::EProcessStimulus);
NFS_DIAGNOSTIC_CODE(0x00623f20, nfs::message::event_names::EProcessStimulus);
NFS_BIND_CODE(0x00623f70, nfs::message::event_names::EQuitDemo);
NFS_DIAGNOSTIC_CODE(0x00623f70, nfs::message::event_names::EQuitDemo);
NFS_BIND_CODE(0x006242e0, nfs::message::event_names::EQuitToFE);
NFS_DIAGNOSTIC_CODE(0x006242e0, nfs::message::event_names::EQuitToFE);
NFS_BIND_CODE(0x00624350, nfs::message::event_names::ERaceSheetOff);
NFS_DIAGNOSTIC_CODE(0x00624350, nfs::message::event_names::ERaceSheetOff);
NFS_BIND_CODE(0x00624430, nfs::message::event_names::ERaceSheetOn);
NFS_DIAGNOSTIC_CODE(0x00624430, nfs::message::event_names::ERaceSheetOn);
NFS_BIND_CODE(0x00624580, nfs::message::event_names::ERandomExplosion);
NFS_DIAGNOSTIC_CODE(0x00624580, nfs::message::event_names::ERandomExplosion);
NFS_BIND_CODE(0x006246a0, nfs::message::event_names::EReloadGame);
NFS_DIAGNOSTIC_CODE(0x006246a0, nfs::message::event_names::EReloadGame);
NFS_BIND_CODE(0x00624710, nfs::message::event_names::EReloadHud);
NFS_DIAGNOSTIC_CODE(0x00624710, nfs::message::event_names::EReloadHud);
NFS_BIND_CODE(0x00624790, nfs::message::event_names::EReportInfraction);
NFS_DIAGNOSTIC_CODE(0x00624790, nfs::message::event_names::EReportInfraction);
NFS_BIND_CODE(0x006247b0, nfs::message::event_names::EReportMilestoneAtStake);
NFS_DIAGNOSTIC_CODE(0x006247b0, nfs::message::event_names::EReportMilestoneAtStake);
NFS_BIND_CODE(0x00624890, nfs::message::event_names::ERequestEventInfoDialog);
NFS_DIAGNOSTIC_CODE(0x00624890, nfs::message::event_names::ERequestEventInfoDialog);
NFS_BIND_CODE(0x00624900, nfs::message::event_names::EResetPlayerCar);
NFS_DIAGNOSTIC_CODE(0x00624900, nfs::message::event_names::EResetPlayerCar);
NFS_BIND_CODE(0x00624980, nfs::message::event_names::EResetProps);
NFS_DIAGNOSTIC_CODE(0x00624980, nfs::message::event_names::EResetProps);
NFS_BIND_CODE(0x006249c0, nfs::message::event_names::EResetSequencer);
NFS_DIAGNOSTIC_CODE(0x006249c0, nfs::message::event_names::EResetSequencer);
NFS_BIND_CODE(0x00624a10, nfs::message::event_names::EResetSystem);
NFS_DIAGNOSTIC_CODE(0x00624a10, nfs::message::event_names::EResetSystem);
NFS_BIND_CODE(0x00624b10, nfs::message::event_names::ERestartRace);
NFS_DIAGNOSTIC_CODE(0x00624b10, nfs::message::event_names::ERestartRace);
NFS_BIND_CODE(0x00624bc0, nfs::message::event_names::EScheduleEvent);
NFS_DIAGNOSTIC_CODE(0x00624bc0, nfs::message::event_names::EScheduleEvent);
NFS_BIND_CODE(0x00624c60, nfs::message::event_names::EScheduleEventUpdate);
NFS_DIAGNOSTIC_CODE(0x00624c60, nfs::message::event_names::EScheduleEventUpdate);
NFS_BIND_CODE(0x00624dd0, nfs::message::event_names::ESetCopAutoSpawnMode);
NFS_DIAGNOSTIC_CODE(0x00624dd0, nfs::message::event_names::ESetCopAutoSpawnMode);
NFS_BIND_CODE(0x00624e10, nfs::message::event_names::ESetPlayerCarReset);
NFS_DIAGNOSTIC_CODE(0x00624e10, nfs::message::event_names::ESetPlayerCarReset);
NFS_BIND_CODE(0x00624ea0, nfs::message::event_names::ESetPlayerCollisionCache);
NFS_DIAGNOSTIC_CODE(0x00624ea0, nfs::message::event_names::ESetPlayerCollisionCache);
NFS_BIND_CODE(0x00624ef0, nfs::message::event_names::ESetSimRate);
NFS_DIAGNOSTIC_CODE(0x00624ef0, nfs::message::event_names::ESetSimRate);
NFS_BIND_CODE(0x00624f30, nfs::message::event_names::EShockObject);
NFS_DIAGNOSTIC_CODE(0x00624f30, nfs::message::event_names::EShockObject);
NFS_BIND_CODE(0x00625010, nfs::message::event_names::EShowMarketingScreen);
NFS_DIAGNOSTIC_CODE(0x00625010, nfs::message::event_names::EShowMarketingScreen);
NFS_BIND_CODE(0x006250f0, nfs::message::event_names::EShowMessageScreen);
NFS_DIAGNOSTIC_CODE(0x006250f0, nfs::message::event_names::EShowMessageScreen);
NFS_BIND_CODE(0x00625120, nfs::message::event_names::EShowMilestones);
NFS_DIAGNOSTIC_CODE(0x00625120, nfs::message::event_names::EShowMilestones);
NFS_BIND_CODE(0x00625140, nfs::message::event_names::EShowRaceCountdown);
NFS_DIAGNOSTIC_CODE(0x00625140, nfs::message::event_names::EShowRaceCountdown);
NFS_BIND_CODE(0x00625180, nfs::message::event_names::EShowRaceOverMessage);
NFS_DIAGNOSTIC_CODE(0x00625180, nfs::message::event_names::EShowRaceOverMessage);
NFS_BIND_CODE(0x00625290, nfs::message::event_names::EShowResults);
NFS_DIAGNOSTIC_CODE(0x00625290, nfs::message::event_names::EShowResults);
NFS_BIND_CODE(0x006252b0, nfs::message::event_names::EShowSMS);
NFS_DIAGNOSTIC_CODE(0x006252b0, nfs::message::event_names::EShowSMS);
NFS_BIND_CODE(0x006252f0, nfs::message::event_names::EShowTimeExtension);
NFS_DIAGNOSTIC_CODE(0x006252f0, nfs::message::event_names::EShowTimeExtension);
NFS_BIND_CODE(0x006253c0, nfs::message::event_names::ESimulate);
NFS_DIAGNOSTIC_CODE(0x006253c0, nfs::message::event_names::ESimulate);
NFS_BIND_CODE(0x00625410, nfs::message::event_names::ESndGameState);
NFS_DIAGNOSTIC_CODE(0x00625410, nfs::message::event_names::ESndGameState);
NFS_BIND_CODE(0x00625490, nfs::message::event_names::ESpawnExplosion);
NFS_DIAGNOSTIC_CODE(0x00625490, nfs::message::event_names::ESpawnExplosion);
NFS_BIND_CODE(0x00625560, nfs::message::event_names::ESpawnFragment);
NFS_DIAGNOSTIC_CODE(0x00625560, nfs::message::event_names::ESpawnFragment);
NFS_BIND_CODE(0x00625580, nfs::message::event_names::ESpawnSmackable);
NFS_DIAGNOSTIC_CODE(0x00625580, nfs::message::event_names::ESpawnSmackable);
NFS_BIND_CODE(0x006255b0, nfs::message::event_names::EStopObjectEffect);
NFS_DIAGNOSTIC_CODE(0x006255b0, nfs::message::event_names::EStopObjectEffect);
NFS_BIND_CODE(0x006255f0, nfs::message::event_names::EStopObjectEffects);
NFS_DIAGNOSTIC_CODE(0x006255f0, nfs::message::event_names::EStopObjectEffects);
NFS_BIND_CODE(0x006256f0, nfs::message::event_names::ETerminateMusic);
NFS_DIAGNOSTIC_CODE(0x006256f0, nfs::message::event_names::ETerminateMusic);
NFS_BIND_CODE(0x00625740, nfs::message::event_names::ETips);
NFS_DIAGNOSTIC_CODE(0x00625740, nfs::message::event_names::ETips);
NFS_BIND_CODE(0x00625780, nfs::message::event_names::ETireBlown);
NFS_DIAGNOSTIC_CODE(0x00625780, nfs::message::event_names::ETireBlown);
NFS_BIND_CODE(0x006257b0, nfs::message::event_names::ETirePunctured);
NFS_DIAGNOSTIC_CODE(0x006257b0, nfs::message::event_names::ETirePunctured);
NFS_BIND_CODE(0x006257e0, nfs::message::event_names::ETriggerMomentNIS);
NFS_DIAGNOSTIC_CODE(0x006257e0, nfs::message::event_names::ETriggerMomentNIS);
NFS_BIND_CODE(0x00625860, nfs::message::event_names::ETuneVehicle);
NFS_DIAGNOSTIC_CODE(0x00625860, nfs::message::event_names::ETuneVehicle);
NFS_BIND_CODE(0x00625900, nfs::message::event_names::EUnPause);
NFS_DIAGNOSTIC_CODE(0x00625900, nfs::message::event_names::EUnPause);
NFS_BIND_CODE(0x00625990, nfs::message::event_names::EVehicleDestroyed);
NFS_DIAGNOSTIC_CODE(0x00625990, nfs::message::event_names::EVehicleDestroyed);
NFS_BIND_CODE(0x006259f0, nfs::message::event_names::EVehicleReset);
NFS_DIAGNOSTIC_CODE(0x006259f0, nfs::message::event_names::EVehicleReset);
NFS_BIND_CODE(0x00625a20, nfs::message::event_names::EWakeObject);
NFS_DIAGNOSTIC_CODE(0x00625a20, nfs::message::event_names::EWakeObject);
NFS_BIND_CODE(0x00625ac0, nfs::message::event_names::EWorldMapOff);
NFS_DIAGNOSTIC_CODE(0x00625ac0, nfs::message::event_names::EWorldMapOff);
NFS_BIND_CODE(0x00625b60, nfs::message::event_names::EWorldMapOn);
NFS_DIAGNOSTIC_CODE(0x00625b60, nfs::message::event_names::EWorldMapOn);
