#include "core/original_data/shared/text_tokens.h"
#include "game/race/status/race_publication.h"
#include "game/race/status/race_status.h"
#include "game/runtime/original_data/objects.h"
#include "game/attrib/instances/gruntimeinstance.h"
#include "core/hook.h"
#include "game/lua/bindings/script_race_startup.h"
#include "game/lua/bindings/script_trigger_control.h"
#include "game/lua/bindings/script_audio_state.h"
#include "game/lua/bindings/script_race_completion.h"
#include "game/lua/bindings/script_engagement_control.h"
#include "game/lua/bindings/script_vehicle_commands.h"
#include "game/lua/bindings/script_cinematic_requests.h"
#include "game/lua/bindings/script_intro_movies.h"
#include "game/lua/bindings/script_trigger_placement.h"
#include "game/lua/bindings/speed_trap_bindings.h"
#include "game/lua/bindings/script_player_context.h"
#include "game/lua/bindings/script_race_notifications.h"
#include "game/lua/bindings/script_career_race.h"
#include "game/lua/bindings/script_vehicle_operations.h"
#include "game/lua/bindings/script_hud_messages.h"
#include "game/lua/bindings/script_racer_progress.h"
#include "game/lua/bindings/script_pursuit_control.h"
#include "game/lua/bindings/character_simulation_bindings.h"
#include "game/lua/bindings/gameplay_activity_requests.h"
#include "game/lua/bindings/player_ai_control.h"
#include "game/lua/bindings/race_start_positions.h"
#include "game/lua/bindings/race_timing.h"
#include "game/lua/bindings/race_activity_transitions.h"
#include "game/lua/bindings/race_initialization.h"
#include "game/lua/bindings/race_participant_commands.h"
#include "game/lua/bindings/race_participant_readiness.h"
#include "game/lua/bindings/post_race_script_flow.h"
#include "game/lua/bindings/post_race_presentation.h"
#include "game/lua/bindings/racer_rewards.h"
#include "game/lua/bindings/binding_event_messages.h"
#include "game/lua/bindings/native_binding_registry.h"
#include "game/lua/bindings/user_data_bindings.h"
#include "game/lua/bindings/native_bindings.h"
#include "game/lua/bindings/game_binding_catalog.h"
#include "game/lua/libraries/library_registration.h"
#include "game/math/scalar/random.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::lua {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// These retail script entries still have separate callback identities.
// Keep their native bare return and let the existing adapters read arguments.
__attribute__((naked, noipa)) void PlayE3Movie() { asm volatile("ret"); }
__attribute__((naked, noipa)) void SetDemoRaceComplete(void*) { asm volatile("ret"); }
__attribute__((naked, noipa)) void StoreDemoPursuitReputation(void*) { asm volatile("ret"); }
__attribute__((naked, noipa)) void HideRaceOverSummary() { asm volatile("ret"); }
__attribute__((naked, noipa)) void AssertDebugCondition(unsigned, const char*) { asm volatile("ret"); }
__attribute__((naked, noipa)) void IntroduceRival() { asm volatile("ret"); }

// These retail debug procedures leave the flag byte in AL; the script
// catalog keeps their separate callback identities and argument shapes.
__attribute__((naked, noipa)) void DebugPrint(const char*) {
    asm volatile("movb %0, %%al\n\tret"
        :: "m"(*reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_0091E0DC))) : "eax");
}

__attribute__((naked, noipa)) void DebugPrintInstance(attrib::GRuntimeInstance*) {
    asm volatile("movb %0, %%al\n\tret"
        :: "m"(*reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_0091E0DC))) : "eax");
}

__attribute__((naked, noipa)) unsigned char PlatformIsNextGen() {
    asm volatile("movb $1, %%al\n\tret" ::: "eax");
}

// One startup registration session holds the original ESI state through every
// callback. Stages are contiguous in publication order; targets are evaluated
// at each registration rather than precomputed before earlier callbacks.
class CatalogSession final {
public:
    explicit CatalogSession(ValueStack* incomingState)
        : state(incomingState), registry(incomingState) {}

    void RegisterAll() {
        RegisterServices();
        RegisterRaceControl();
        PublishRaceStatus();
        RegisterPresentation();
    }

private:
    void RegisterServices();
    void RegisterRaceControl();
    void PublishRaceStatus();
    void RegisterPresentation();

    ValueStack* const state;
    NativeBindingRegistry registry;
    const char* const table = Text(NFS_AT(rdata_008A536C));  // Table
    const char* const activity = Text(NFS_AT(rdata_008A535C));  // Activity
    const char* const audio = Text(NFS_AT(rdata_008A5344));  // Audio
    const char* const miniMap = Text(NFS_AT(rdata_008A5318));  // MiniMap
    const char* const bin = Text(NFS_AT(rdata_008A52EC, 0x10));  // Bin
    const char* const math = Text(NFS_AT(rdata_008A52D8));  // Math
    const char* const camera = Text(NFS_AT(rdata_008A52BC));  // Camera
    const char* const nis = Text(NFS_AT(rdata_008A52A0, 0x10));  // NIS
    const char* const movie = Text(NFS_AT(movieFieldToken));  // Movie
    const char* const debug = Text(NFS_AT(rdata_00894938));  // Debug
    const char* const demo = Text(NFS_AT(rdata_008A5254));  // Demo
    const char* const hud = Text(NFS_AT(rdata_008A5218, 0x14));  // HUD
    const char* const game = Text(NFS_AT(rdata_008A5200));  // Game
    const char* const platform = Text(NFS_AT(rdata_008A4CA0));  // Platform
    const char* const raceStatus = Text(NFS_AT(rdata_008A3A70));  // GRaceStatus
    const char* const simable = Text(NFS_AT(rdata_008A4750));  // ISimable

};

void CatalogSession::RegisterServices() {
    // Randomize
    LibraryRegistration::RegisterFunction(state, table, Text(NFS_AT(rdata_008A5374)),
        reinterpret_cast<void*>(CodeAddress(0x00618ac0u)));
    // Run
    registry.RegisterClosure(
        activity, Text(NFS_AT(rdata_008A5368)),
        reinterpret_cast<unsigned>(&RaceActivityTransitions::Restart), &bindings::CallObjectProcedure);
    // Suspend
    registry.RegisterClosure(
        activity, Text(NFS_AT(rdata_008A5354)),
        CodeAddress(0x006048d0u), &bindings::CallObjectProcedure);
    // SetFlag
    registry.RegisterClosure(
        audio, Text(NFS_AT(rdata_008A534C)),
        reinterpret_cast<unsigned>(&ScriptAudioState::SetFlag), &bindings::CallTextBooleanProcedure);
    // Audio.IsCopSpeechPlaying
    registry.RegisterClosure(
        audio, Text(NFS_AT(rdata_008A5330)),
        reinterpret_cast<unsigned>(&ScriptAudioState::IsCopSpeechPlaying), &bindings::BooleanFromProcedure);
    // MiniMap.AddEngagedRace
    registry.RegisterClosure(
        miniMap, Text(NFS_AT(rdata_008A5320)),
        reinterpret_cast<unsigned>(&ScriptCareerRace::EngagedRaceRecord), &bindings::CallObjectProcedure);
    // Bin.GetNumChallengesPassed
    registry.RegisterClosure(
        bin, Text(NFS_AT(rdata_008A5300)),
        reinterpret_cast<unsigned>(&ScriptCareerRace::CountChallengesPassed), &bindings::IntegerFromInteger);
    // GetNumRacesWon
    registry.RegisterClosure(
        bin, Text(NFS_AT(rdata_008A52EC)),
        reinterpret_cast<unsigned>(&ScriptCareerRace::CountRacesWon), &bindings::IntegerFromInteger);
    // RandomInt
    registry.RegisterClosure(
        math, Text(NFS_AT(rdata_008A52E0)),
        reinterpret_cast<unsigned>(&::nfs::math::RandomOneBased), &bindings::IntegerFromInteger);
    // Camera.SetGenericCamera
    registry.RegisterClosure(
        camera, Text(NFS_AT(rdata_008A52C4)),
        reinterpret_cast<unsigned>(&ScriptCinematicRequests::SetCamera), &bindings::CallTwoTextsProcedure);
    // Play
    registry.RegisterClosure(
        nis, Text(NFS_AT(rdata_008A52B4)),
        reinterpret_cast<unsigned>(&ScriptCinematicRequests::PlaySequence), &bindings::CallObjectTwoTextsIntegerTwoTextsProcedure);
    // PlayHackE3FMV
    registry.RegisterClosure(
        movie, Text(NFS_AT(rdata_008A52A0)),
        reinterpret_cast<unsigned>(&PlayE3Movie), &bindings::CallProcedure);
    // Print
    registry.RegisterClosure(
        debug, Text(NFS_AT(rdata_008A5298)),
        reinterpret_cast<unsigned>(&DebugPrint), &bindings::CallTextProcedure);
    // PrintInstance
    registry.RegisterClosure(
        debug, Text(NFS_AT(rdata_008A5288)),
        reinterpret_cast<unsigned>(&DebugPrintInstance), &bindings::CallObjectProcedure);
    // Debug.ShowScreenMessage
    registry.RegisterClosure(
        debug, Text(NFS_AT(rdata_008A5274)),
        reinterpret_cast<unsigned>(&ScriptHudMessages::ShowScreenMessage), &bindings::CallTextNumberProcedure);
    // Demo.SetRaceCompleteForFE
    registry.RegisterClosure(
        demo, Text(NFS_AT(rdata_008A525C)),
        reinterpret_cast<unsigned>(&SetDemoRaceComplete), &bindings::CallObjectProcedure);
    // Demo.StorePursuitRepForFE
    registry.RegisterClosure(
        demo, Text(NFS_AT(rdata_008A523C)),
        reinterpret_cast<unsigned>(&StoreDemoPursuitReputation), &bindings::CallObjectProcedure);
    // ShowMessage
    registry.RegisterClosure(
        hud, Text(NFS_AT(rdata_008A5230)),
        reinterpret_cast<unsigned>(&ScriptHudMessages::ShowLocalizedMessage), &bindings::CallTextProcedure);
    // HUD.ShowTimeExtension
    registry.RegisterClosure(
        hud, Text(NFS_AT(rdata_008A5218)),
        reinterpret_cast<unsigned>(&ScriptHudMessages::ShowTimeExtension), &bindings::CallNumberProcedure);
}

void CatalogSession::RegisterRaceControl() {
    // SabotageEngine
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A5208)),
        reinterpret_cast<unsigned>(&ScriptVehicleOperations::SabotageEngine), &bindings::CallSimulationObjectNumberProcedure);
    // BlowEngine
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A51F4)),
        reinterpret_cast<unsigned>(&ScriptVehicleOperations::BlowEngine), &bindings::CallSimulationObjectProcedure);
    // Game.DetachCameraFromRacer
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A51DC)),
        reinterpret_cast<unsigned>(&ScriptRacerProgress::DetachCamera), &bindings::CallSimulationObjectProcedure);
    // Game.ChallengeComplete
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A51C8)),
        reinterpret_cast<unsigned>(&ScriptRacerProgress::CompleteChallenge), &bindings::CallSimulationObjectProcedure);
    // ClearAIControl
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A51B8)),
        reinterpret_cast<unsigned>(&PlayerAIControl::Clear), &bindings::CallIntegerProcedure);
    // ForceAIControl
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A51A8)),
        reinterpret_cast<unsigned>(&PlayerAIControl::Force), &bindings::CallIntegerProcedure);
    // InitRacers
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A519C)),
        reinterpret_cast<unsigned>(&RaceInitialization::Initialize), &bindings::CallObjectProcedure);
    // Game.WarpPlayerToTrigger
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A5188)),
        reinterpret_cast<unsigned>(&ScriptTriggerPlacement::WarpPlayer), &bindings::CallObjectProcedure);
    // ResetTrigger
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A5178)),
        reinterpret_cast<unsigned>(&ScriptTriggerControl::Reset), &bindings::CallObjectProcedure);
    // Game.SetPlayerStartPosition
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A5160)),
        reinterpret_cast<unsigned>(&ScriptTriggerControl::SetPlayerStartPosition), &bindings::CallObjectProcedure);
    // SetRacerGoal
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A5150)),
        reinterpret_cast<unsigned>(&RaceParticipantCommands::SetRacerGoal), &bindings::CallIntegerObjectProcedure);
    // Game.SetRacerLapsLeft
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A513C)),
        reinterpret_cast<unsigned>(&ScriptRacerProgress::Record), &bindings::CallTwoIntegersProcedure);
    // KnockoutRacer
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A512C)),
        reinterpret_cast<unsigned>(&RaceParticipantCommands::KnockoutRacer), &bindings::CallSimulationObjectProcedure);
    // TotalRacer
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A5120)),
        reinterpret_cast<unsigned>(&RaceParticipantCommands::KnockoutRacer), &bindings::CallSimulationObjectProcedure);
    // Game.NotifyRacePlacement
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A510C)),
        reinterpret_cast<unsigned>(&ScriptRaceNotifications::Placement), &bindings::CallObjectSimulationObjectIntegerProcedure);
    // Game.NotifySpeedTrapTriggered
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A50F0)),
        reinterpret_cast<unsigned>(&ScriptSpeedTrap::Notify), &bindings::CallTwoObjectsSimulationObjectNumberProcedure);
    // Game.NotifyCheckpointReached
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A50D8)),
        reinterpret_cast<unsigned>(&ScriptRacerProgress::ReachCheckpoint), &bindings::CallSimulationObjectIntegerProcedure);
    // Game.NotifyLapFinished
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A50C4)),
        reinterpret_cast<unsigned>(&ScriptRacerProgress::CompleteLap), &bindings::CallSimulationObjectIntegerProcedure);
    // Game.NotifyRaceFinished
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A50B0)),
        reinterpret_cast<unsigned>(&ScriptRaceCompletion::NotifyFinished), &bindings::CallSimulationObjectProcedure);
    // Game.SetRaceActivity
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A50A0)),
        reinterpret_cast<unsigned>(&ScriptRaceStartup::SetActivity), &bindings::CallObjectProcedure);
    // StartRace
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A5094)),
        reinterpret_cast<unsigned>(&ScriptRaceStartup::Start), &bindings::CallObjectProcedure);
    // Game.StartRaceTimers
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A5084)),
        reinterpret_cast<unsigned>(&RaceTiming::StartAll), &bindings::CallProcedure);
    // Game.SaveStartPositions
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A5070)),
        reinterpret_cast<unsigned>(&RaceStartPositions::Capture), &bindings::CallProcedure);
    // Game.RestoreStartPositions
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A5058)),
        reinterpret_cast<unsigned>(&RaceStartPositions::Restore), &bindings::CallProcedure);
    // Game.EnterPostRaceFlow
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A5044)),
        reinterpret_cast<unsigned>(&PostRaceScriptFlow::Enter), &bindings::CallProcedure);
    // Game.ShowOnlinePostRaceScreen
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A5028)),
        reinterpret_cast<unsigned>(&PostRacePresentation::ShowOnline), &bindings::BooleanFromProcedure);
    // SetCopsEnabled
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A5018)),
        reinterpret_cast<unsigned>(&ScriptPursuitControl::SetCopsEnabled), &bindings::CallBooleanProcedure);
    // Game.NoNewPursuitsOrCops
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A5004)),
        reinterpret_cast<unsigned>(&ScriptPursuitControl::NoNewPursuitsOrCops), &bindings::CallProcedure);
    // Game.ForcePursuitStart
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4FF0)),
        reinterpret_cast<unsigned>(&ScriptPursuitControl::ForceStart), &bindings::CallIntegerProcedure);
    // Game.EnterEngagableTrigger
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4FD8)),
        reinterpret_cast<unsigned>(&GameplayActivityRequests::EnterTrigger), &bindings::CallObjectProcedure);
    // Game.ExitEngagableTrigger
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4FC0)),
        reinterpret_cast<unsigned>(&GameplayActivityRequests::ExitTrigger), &bindings::CallObjectProcedure);
    // EnterGateZone
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4FB0)),
        reinterpret_cast<unsigned>(&ScriptPursuitControl::EnterGate), &bindings::CallObjectTextProcedure);
    // ExitGateZone
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4FA0)),
        reinterpret_cast<unsigned>(&ScriptPursuitControl::ExitGate), &bindings::CallObjectTextProcedure);
    // Game.ShowRaceOverSummary
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4F8C)),
        reinterpret_cast<unsigned>(&PostRaceScriptFlow::ShowSummary), &bindings::CallProcedure);
    // Game.HideRaceOverSummary
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4F78)),
        reinterpret_cast<unsigned>(&HideRaceOverSummary), &bindings::CallProcedure);
    // Game.SetTrafficSpeed
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4F68)),
        reinterpret_cast<unsigned>(&ScriptVehicleCommands::SetTrafficSpeed), &bindings::CallObjectTwoNumbersProcedure);
    // SpawnCop
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4F5C)),
        reinterpret_cast<unsigned>(&CharacterSimulationBindings::SpawnCop), &bindings::CallObjectTextTwoBooleansProcedure);
    // SpawnCharacter
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4F4C)),
        reinterpret_cast<unsigned>(&CharacterSimulationBindings::SpawnCharacter), &bindings::CallThreeObjectsNumberProcedure);
    // Game.UnspawnCharacter
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4F38)),
        reinterpret_cast<unsigned>(&CharacterSimulationBindings::UnspawnCharacter), &bindings::CallObjectProcedure);
    // Game.SendCharacterStimulus
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4F20)),
        reinterpret_cast<unsigned>(&CharacterSimulationBindings::SendStimulus), &bindings::CallObjectTextProcedure);
    // JackKnife
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4F14)),
        reinterpret_cast<unsigned>(&ScriptVehicleCommands::JackKnife), &bindings::CallObjectProcedure);
    // SetAllStaging
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4F04)),
        reinterpret_cast<unsigned>(&RaceParticipantReadiness::SetStaging), &bindings::CallBooleanProcedure);
    // ShowPauseMenu
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4EF4)),
        reinterpret_cast<unsigned>(&GameplayActivityRequests::Pause), &bindings::CallProcedure);
    // AwardCash
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4EE8)),
        reinterpret_cast<unsigned>(&RacerRewards::AwardPoints), &bindings::CallSimulationObjectNumberProcedure);
    // AwardPoints
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4EDC)),
        reinterpret_cast<unsigned>(&RacerRewards::AwardPoints), &bindings::CallSimulationObjectNumberProcedure);
    // Game.ChallengeCompleted
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4EC8)),
        reinterpret_cast<unsigned>(&ScriptCareerRace::NotifyChallengeCompleted), &bindings::CallProcedure);
    // UnlockRace
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4EBC)),
        reinterpret_cast<unsigned>(&RaceActivityTransitions::Unlock), &bindings::CallObjectProcedure);
    // Game.NotifyCountdownDone
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4EA8)),
        reinterpret_cast<unsigned>(&RaceParticipantReadiness::NotifyCountdownDone), &bindings::CallProcedure);
    // Game.ResetCopsForRestart
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4E94)),
        reinterpret_cast<unsigned>(&ScriptPursuitControl::ResetCopsForRestart), &bindings::CallProcedure);
    // Game.ShowTriggerIcon
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4E84)),
        reinterpret_cast<unsigned>(&ScriptTriggerControl::ShowIcon), &bindings::CallObjectProcedure);
    // Game.HideTriggerIcon
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4E74)),
        reinterpret_cast<unsigned>(&ScriptTriggerControl::HideIcon), &bindings::CallObjectProcedure);
    // Game.WarpToMarkerWhenRoaming
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4E5C)),
        reinterpret_cast<unsigned>(&ScriptCareerRace::SetRoamingActivity), &bindings::CallObjectProcedure);
    // Game.DoSpecialFinalization
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4E44)),
        reinterpret_cast<unsigned>(&ScriptCareerRace::FindActivityParameters), &bindings::CallObjectProcedure);
    // Game.IsActiveSpeedTrap
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4E30)),
        reinterpret_cast<unsigned>(&ScriptSpeedTrap::IsActive), &bindings::BooleanFromObject);
    // Game.IsActiveMenuGate
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4E1C)),
        reinterpret_cast<unsigned>(&ScriptEngagementControl::IsActiveMenuGate), &bindings::BooleanFromObject);
    // GetSimTime
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4E10)),
        CodeAddress(0x00604cd0u), &bindings::NumberFromProcedure);
    // GetRacerIndex
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4E00)),
        CodeAddress(0x0060dae0u), &bindings::IntegerFromSimulationObject);
    // Game.GetRacerElement
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4DF0)),
        reinterpret_cast<unsigned>(&ScriptRacerProgress::Element), &bindings::SimulationObjectFromInteger);
    // Game.GetPlayerElement
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4DDC)),
        reinterpret_cast<unsigned>(&ScriptPlayerContext::Element), &bindings::SimulationObjectFromInteger);
    // Game.GetRacerCharacter
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4DC8)),
        reinterpret_cast<unsigned>(&ScriptRacerProgress::Character), &bindings::RuntimeInstanceFromInteger);
    // GetNumRacers
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4DB8)),
        CodeAddress(0x00604e00u), &bindings::IntegerFromProcedure);
    // Game.GetSimableSpeedKmh
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4DA4)),
        reinterpret_cast<unsigned>(&ScriptVehicleOperations::SpeedKmh), &bindings::NumberFromSimulationObject);
    // RacerIsHuman
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4D94)),
        reinterpret_cast<unsigned>(&ScriptRacerProgress::IsHuman), &bindings::BooleanFromInteger);
    // PlayerIsLocal
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4D84)),
        reinterpret_cast<unsigned>(&ScriptPlayerContext::IsLocalElement), &bindings::BooleanFromSimulationObject);
    // Game.IsRaceCompleted
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4D74)),
        reinterpret_cast<unsigned>(&ScriptCareerRace::IsCompleted), &bindings::BooleanFromObject);
    // IsRaceUnlocked
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4D64)),
        reinterpret_cast<unsigned>(&ScriptCareerRace::IsUnlocked), &bindings::BooleanFromObject);
    // IsOnlineGame
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4D54)),
        reinterpret_cast<unsigned>(&ScriptCareerRace::IsOnlineGame), &bindings::BooleanFromProcedure);
    // IsLANGame
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4D48)),
        reinterpret_cast<unsigned>(&ScriptCareerRace::IsLANGame), &bindings::BooleanFromProcedure);
    // AllRacersDone
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4D38)),
        reinterpret_cast<unsigned>(&ScriptRacerProgress::AllFinished), &bindings::BooleanFromProcedure);
    // Game.AllHumanPlayersDone
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4D24)),
        reinterpret_cast<unsigned>(&RaceParticipantReadiness::AllHumanPlayersDone), &bindings::BooleanFromProcedure);
    // Game.SimableDistance
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4D14)),
        reinterpret_cast<unsigned>(&ScriptVehicleOperations::DistanceToRuntimeObject), &bindings::NumberFromSimulationObjectAndObject);
    // SimableAngle
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4D04)),
        reinterpret_cast<unsigned>(&ScriptVehicleOperations::ForwardAlignment), &bindings::NumberFromSimulationObjectAndObject);
    // Game.AllowEngageEvents
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4CF0)),
        reinterpret_cast<unsigned>(&ScriptEngagementControl::AllowEvents), &bindings::BooleanFromProcedure);
    // AllowMenuGates
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4CE0)),
        reinterpret_cast<unsigned>(&ScriptEngagementControl::AllowMenuGates), &bindings::BooleanFromProcedure);
    // Game.AllowEngageSafehouse
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4CC8)),
        reinterpret_cast<unsigned>(&ScriptEngagementControl::AllowSafehouse), &bindings::BooleanFromProcedure);
    // DoSpecialSetup
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4CB8)),
        reinterpret_cast<unsigned>(&ScriptCareerRace::PrepareSpecialRace), &bindings::BooleanFromObject);
    // IsNextGen
    registry.RegisterClosure(
        platform, Text(NFS_AT(rdata_008A4CAC)),
        reinterpret_cast<unsigned>(&PlatformIsNextGen), &bindings::BooleanFromProcedure);
}

void CatalogSession::PublishRaceStatus() {
    // RaceStatus, the script name of the instance at 0x0091E000
    const UserDataGlobalArguments raceStatusObject{
        Global<void*>(::nfs::race::PublishedRaceStatus::Address()), Text(NFS_AT(rdata_008A3A70))};
    UserDataBindings::PublishGlobal(state,
        Text(NFS_AT(rdata_008A4C94)), raceStatusObject);
    // GRaceStatus.ClearRacers
    registry.RegisterProperty(
        raceStatus, Text(NFS_AT(rdata_008A4C88)),
        CodeAddress(0x005e30a0u), 0u, &bindings::CallMember);
    // GRaceStatus.AddRacer
    registry.RegisterProperty(
        raceStatus, Text(NFS_AT(rdata_008A4C7C)),
        CodeAddress(0x00601f90u), 0u, &bindings::CallMemberWithObject);
    // GRaceStatus.AddAvailableEventToMap
    registry.RegisterProperty(
        raceStatus, Text(NFS_AT(rdata_008A4C64)),
        CodeAddress(0x005dbf20u), 0u, &bindings::CallMemberWithTwoObjects);
    // GRaceStatus.AddSpeedTrapToMap
    registry.RegisterProperty(
        raceStatus, Text(NFS_AT(rdata_008A4C50)),
        CodeAddress(0x005dbf30u), 0u, &bindings::CallMemberWithObject);
    // GRaceStatus.ClearCheckpoints
    registry.RegisterProperty(
        raceStatus, Text(NFS_AT(rdata_008A4C3C)),
        CodeAddress(0x005eeb40u), 0u, &bindings::CallMember);
    // GRaceStatus.AddCheckpoint
    registry.RegisterProperty(
        raceStatus, Text(NFS_AT(rdata_008A4C2C)),
        CodeAddress(0x005f5c20u), 0u, &bindings::CallMemberWithObject);
    // GRaceStatus.SetNextCheckpointPos
    registry.RegisterProperty(
        raceStatus, Text(NFS_AT(rdata_008A4C14)),
        CodeAddress(0x005fe660u), 0u, &bindings::CallMemberWithObject);
    // GRaceStatus.SetRoaming
    registry.RegisterProperty(
        raceStatus, Text(NFS_AT(rdata_008A4C08)),
        CodeAddress(0x005fe3e0u), 0u, &bindings::CallMember);
    // GRaceStatus.SetIsLoading
    registry.RegisterProperty(
        raceStatus, Text(NFS_AT(rdata_008A4BF8)),
        CodeAddress(0x005db3e0u), 0u, &bindings::CallMemberWithBoolean);
    // GRaceStatus.EnterSuddenDeath
    registry.RegisterProperty(
        raceStatus, Text(NFS_AT(rdata_008A4BE4)),
        reinterpret_cast<unsigned>(&race::RaceStatus::EnterSuddenDeath), 0u, &bindings::CallMember);
    // GRaceStatus.AwardBonusTime
    registry.RegisterProperty(
        raceStatus, Text(NFS_AT(rdata_008A4BD4)),
        CodeAddress(0x005fe600u), 0u, &bindings::CallMemberWithNumber);
    // GRaceStatus.SetActivelyRacing
    registry.RegisterProperty(
        raceStatus, Text(NFS_AT(rdata_008A4BC0)),
        CodeAddress(0x00604050u), 0u, &bindings::CallMemberWithBoolean);
    // GRaceStatus.SetTaskTime
    registry.RegisterProperty(
        raceStatus, Text(NFS_AT(rdata_008A4BB4)),
        CodeAddress(0x00604040u), 0u, &bindings::CallMemberWithNumber);
    // GRaceStatus.DisableBarriers
    registry.RegisterProperty(
        raceStatus, Text(NFS_AT(rdata_008A4BA4)),
        CodeAddress(0x005dbf00u), 0u, &bindings::CallMember);
    // GRaceStatus.EnableBinBarriers
    registry.RegisterProperty(
        raceStatus, Text(NFS_AT(rdata_008A4B90)),
        CodeAddress(0x005e3020u), 0u, &bindings::CallMember);
    // GRaceStatus.NotifyScriptWhenLoaded
    registry.RegisterProperty(
        raceStatus, Text(NFS_AT(rdata_008A4B78)),
        CodeAddress(0x005eea60u), 0u, &bindings::CallMember);
    // GRaceStatus.SetHasBeenWon
    registry.RegisterProperty(
        raceStatus, Text(NFS_AT(rdata_008A4B68)),
        reinterpret_cast<unsigned>(&race::RaceStatus::SetHasBeenWon), 0u,
        &bindings::CallMemberWithBoolean);
}

void CatalogSession::RegisterPresentation() {
    // Game.GetPlayerBounty
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4B58)),
        reinterpret_cast<unsigned>(&RacerRewards::PlayerBounty), &bindings::IntegerFromProcedure);
    // Game.AwardPlayerBounty
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4B44)),
        reinterpret_cast<unsigned>(&RacerRewards::AwardPlayerBounty), &bindings::CallIntegerProcedure);
    // JumpToCarLot
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4B34)),
        reinterpret_cast<unsigned>(&GameplayActivityRequests::ReturnToCarLot), &bindings::CallProcedure);
    // AbandonRace
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4B28)),
        reinterpret_cast<unsigned>(&PostRaceScriptFlow::Abandon), &bindings::CallProcedure);
    // Game.JumpToSafeHouse
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4B18)),
        reinterpret_cast<unsigned>(&GameplayActivityRequests::ReturnToSafeHouse), &bindings::CallProcedure);
    // ISimable.IsPlayer
    registry.RegisterProperty(
        simable, Text(NFS_AT(rdata_008A4B0C)),
        CodeAddress(0x00609f10u), 0u, &bindings::BooleanFromSimulationMember);
    // SetTimer
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4B00)),
        reinterpret_cast<unsigned>(&RaceTiming::SetNamedTimer), &bindings::CallTextNumberProcedure);
    // KillTimer
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4AF4)),
        reinterpret_cast<unsigned>(&RaceTiming::KillNamedTimer), &bindings::CallTextProcedure);
    // ShowGPS
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4AEC)),
        reinterpret_cast<unsigned>(&ScriptHudMessages::ShowGPS), &bindings::CallBooleanProcedure);
    // Game.NavigatePlayerTo
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4AD8)),
        reinterpret_cast<unsigned>(&ScriptPlayerContext::Navigate), &bindings::CallTwoObjectsNumberBooleanProcedure);
    // Assert
    registry.RegisterClosure(
        debug, Text(NFS_AT(rdata_008A4AD0)),
        reinterpret_cast<unsigned>(&AssertDebugCondition), &bindings::CallBooleanTextProcedure);
    // Game.NotifyActivityFinsihed
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4AB8)),
        reinterpret_cast<unsigned>(&ScriptRaceNotifications::Finished), &bindings::CallObjectProcedure);
    // Game.SkipCareerIntro
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4AA8)),
        reinterpret_cast<unsigned>(&ScriptCareerRace::SkipCareerIntro), &bindings::BooleanFromProcedure);
    // Game.SetChanceOfRain
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4A98)),
        reinterpret_cast<unsigned>(&ScriptCareerRace::SetChanceOfRain), &bindings::CallNumberProcedure);
    // Fade
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4A90)),
        reinterpret_cast<unsigned>(&GameplayActivityRequests::Fade), &bindings::CallProcedure);
    // IntroduceRival
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4A80)),
        reinterpret_cast<unsigned>(&IntroduceRival), &bindings::CallProcedure);
    // PlayTutorial
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4A70)),
        reinterpret_cast<unsigned>(&ScriptIntroMovies::PlayTutorial), &bindings::CallProcedure);
    // Game.DoSafeHouseIntro
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4A5C)),
        reinterpret_cast<unsigned>(&ScriptIntroMovies::BeginSafehouseIntro), &bindings::CallObjectProcedure);
    // Game.DoZoneMenuAction
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4A48)),
        reinterpret_cast<unsigned>(&ScriptEngagementControl::PerformZoneMenuAction), &bindings::CallObjectProcedure);
    // Game.SetCurrentTimeOfDay
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4A34)),
        reinterpret_cast<unsigned>(&ScriptCareerRace::ApplyTimeOfDay), &bindings::BooleanFromObject);
    // ReloadWorld
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4A28)),
        reinterpret_cast<unsigned>(&GameplayActivityRequests::ReloadWorld), &bindings::CallObjectProcedure);
    // IsCareerMode
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4A18)),
        reinterpret_cast<unsigned>(&ScriptCareerRace::IsCareerMode), &bindings::BooleanFromProcedure);
    // IsSplitScreen
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4A08)),
        reinterpret_cast<unsigned>(&ScriptCareerRace::IsSplitScreen), &bindings::BooleanFromProcedure);
    // SetHasRapSheet
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A49F8)),
        reinterpret_cast<unsigned>(&ScriptCareerRace::MarkRapSheet), &bindings::CallProcedure);
    // SetWorldHeat
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A49E8)),
        reinterpret_cast<unsigned>(&ScriptPursuitControl::SetHeat), &bindings::CallNumberProcedure);
    // Game.ShowWinningPostRaceScreen
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A49CC)),
        reinterpret_cast<unsigned>(&PostRacePresentation::ShowWinning), &bindings::CallProcedure);
    // Game.ShowLosingPostRaceScreen
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A49B0)),
        reinterpret_cast<unsigned>(&PostRacePresentation::ShowLosing), &bindings::CallProcedure);
    // Game.PreventPlayerBeingBusted
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4994)),
        reinterpret_cast<unsigned>(&ScriptPursuitControl::PreventPlayerBeingBusted), &bindings::CallProcedure);
    // Game.CalculateRanking
    registry.RegisterClosure(
        game, Text(NFS_AT(rdata_008A4980)),
        reinterpret_cast<unsigned>(&PostRaceScriptFlow::Ranking), &bindings::IntegerFromSimulationObjectAndInteger);
}

} // namespace

void NFS_THISCALL GameBindingCatalog::Register(void*, ValueStack* state) {
    CatalogSession session(state);
    session.RegisterAll();
}

} // namespace nfs::lua

NFS_BIND_CODE(0x00604c70, nfs::lua::DebugPrint);
NFS_DIAGNOSTIC_CODE(0x00604c70, nfs::lua::DebugPrint);

NFS_BIND_CODE(0x00604c80, nfs::lua::DebugPrintInstance);
NFS_DIAGNOSTIC_CODE(0x00604c80, nfs::lua::DebugPrintInstance);

NFS_BIND_CODE(0x00604cc0, nfs::lua::PlatformIsNextGen);
NFS_DIAGNOSTIC_CODE(0x00604cc0, nfs::lua::PlatformIsNextGen);
