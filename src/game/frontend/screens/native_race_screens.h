#pragma once
#include "game/frontend/messages/native_sms_mailbox.h"
#include "game/frontend/screens/native_performance_tuning.h"

#include "game/frontend/engine/native_frontend_events.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/frontend/screens/native_race_options.h"
#include "game/frontend/screens/native_pause_settings.h"
#include "game/frontend/screens/native_quit_dialog.h"
#include "game/frontend/screens/native_pursuit_rewards.h"
#include "game/frontend/map/native_minimap.h"
#include "game/frontend/widgets/native_hud_feature_state.h"
#include <filesystem>
#include "game/math/calculation.h"
#include <span>
#include "game/car/powertrain/shift_event_sink.h"

namespace nfs::render { class TextureArchive; }
namespace nfs::frontend::native {
class NativeTextResources;
// Load once with the frontend's resource context, before uploading textures.
// Race restarts only bind fresh screen instances from these resident images.
bool LoadRaceScreenResources(NativePackageRegistry&, NativeTextResources&, render::TextureArchive&,
                             const std::filesystem::path& dataRoot, std::string& error);
struct RaceHudEntrant {
    unsigned position=1;
    std::u16string name;
    bool player=false;
    bool knockedOut=false, busted=false;
    unsigned opponentIndex=0;
    float progressPercent=0;
    float speedtrapScore=0;
};
struct RaceHudMilestone {unsigned iconHash=0;bool complete=false;};
struct RaceHudState {
    float speedbreakerLevel=1;
    bool speedbreakerActive=false;
    unsigned lap=1, laps=1, position=1, racers=1;
    float speedMetresPerSecond=0, elapsedSeconds=0, lapSeconds=0, progress=0;
    float engineRpm=0, redlineRpm=0, maximumRpm=0;
    float nitrousCharge=0,inductionPressure=0;
    float trackLength=0;
    int gear=1;
    bool metric=true, circuit=true, freeRoam=false;
    bool inPursuit=false,busted=false;
    bool pursuitRace=false;
    unsigned neighbourhoodName=0;
    float pursuitSeconds=0;
    unsigned pursuitBounty=0, pursuitInfractions=0, pursuitCostToState=0;
    unsigned pursuitCops=0,pursuitCopsDamaged=0;
    float pursuitHeat=1,pursuitMeter=0,cooldownProgress=0;
    std::span<const RaceHudEntrant> entrants;
    unsigned pursuitCopsDestroyed=0;
    bool tollbooth=false;
    bool speedtrap=false;
    bool drag=false;
    float dragHeat=0,dragRpmFraction=0;
    unsigned dragShiftGrade=0;
    float countdownSeconds=0;
    unsigned tollboothsCrossed=0,tollbooths=0;
};
struct RaceResult {
    unsigned position=1;
    std::u16string name;
    float elapsedSeconds=0;
    bool finished=true;
    float speedtrapScore=0;
    std::vector<float> speedtrapMetresPerSecond;
    std::vector<unsigned> speedtrapRanks;
    unsigned speedtrapRacer=0;
    unsigned racer=0,statusHash=0,completedLaps=0;
    bool player=false,retired=false;
    float topSpeed=0,speedAwardTime=0,distanceAwardTime=0;
    math::Calculation averageSpeed=0;
    unsigned perfectShifts=0,trafficCollisions=0;
    std::array<float,4> splits{};
    std::array<int,4> splitPositions{};
    std::vector<float> laps;
};
enum class RaceScreenAction { None, Resume, Restart, ReturnToFrontend, ReturnToFreeRoam, CloseSpeedCamera, PerformanceTuning };

// Native consumers of HUD_SingleRace/Pause_Main/PostRace_Results. The race
// owns timing and finish detection; this owner only presents supplied state.
class NativeRaceScreens {
public:
    bool BindPackages(NativePackageRegistry&, NativeTextResources&, std::string& error);
    bool ConfigureGauge(unsigned style,unsigned ceiling,render::TextureArchive&,void* device,
                        const std::filesystem::path& root,std::string& error,float redlinePosition=0,bool hasInduction=false,
                        bool drag=false,float dragRedlinePosition=0);
    void SetGaugeColours(const std::array<unsigned,3>& colours){gaugeColours_=colours;}
    void SetHudMinimap(NativeMinimap* map) {borrowedMinimap_=map;Map().SetHudOffset(minimapOffset_);}
    bool BindMinimap(render::TextureArchive& textures,void* device,
        const std::filesystem::path& root,std::string_view event,std::string& error) {
        return Map().Bind(hud_,textures,device,root,event,error);
    }
    bool UpdateMinimap(const float* position,const float* facing,float speed,
                      bool inRace,std::uint8_t mapMode,std::string& error) {
        if(!Map().Update(position,facing,speed,inRace,mapMode,error))return false;
        ApplyMinimapMode(mapMode);return true;
    }
    void ApplyMinimapMode(std::uint8_t);
    render::TextureArchive* MinimapTextures() {return Map().Textures();}
    void SetMinimapPolice(unsigned index,const float* position,const float* facing) {
        Map().SetPolice(index,position,facing);
    }
    void SetMinimapOpponent(unsigned index,const float* position,const float* facing) {
        Map().SetOpponent(index,position,facing);
    }
    void SetMinimapScriptedCheckpoint(const float* position,bool visible) {Map().SetScriptedCheckpoint(position,visible);}
    void SetMinimapSafehouse(const float* position) {Map().SetSafehouse(position);}
    void ClearMinimapBreakerIcons(const float* position,float radius) {
        Map().ClearBreakerIconsWithinSphere(position,radius);
    }
    void SetMinimapFacilityMask(unsigned mask) {Map().SetFacilityMask(mask);}
    void SetMinimapGameplayState(bool raceActive,bool pursuitActive,bool cooldown,bool cinematic) {
        Map().SetGameplayState(raceActive,pursuitActive,cooldown,cinematic);
    }
    void BeginRace(bool freeRoam=false,bool career=false,bool drag=false);
    void SetCanAbandonToFreeRoam(bool enabled) {canAbandonToFreeRoam_=enabled;}
    void SetSafehouseInvitation(bool visible);
    bool SafehouseInvitationReady() const;
    void SetPerformanceTuningAccess(bool shown,bool enabled){tuningShown_=shown;tuningEnabled_=enabled;}
    bool OpenPerformanceTuning(NativePackageRegistry&,NativeTextResources&,const render::TextureArchive&,const NativePerformanceSettings&,std::string&);
    std::optional<NativePerformanceTuning::Result> TakePerformanceTuningResult();
    void Busted(bool allowFreeRoam,bool challenge);
    void DragShiftEvents(std::span<const car::ShiftEventPayload>,unsigned grade);
    void Update(const RaceHudState&);
    void SetViewport(unsigned width,unsigned height);
    // LeaderBoard::ShowSplitTime57AB10; false retains the pending notice.
    bool PublishSplitTime(float seconds,bool leading);
    void PublishSlowSpeedCamera();
    void PublishSpeedtrapNotice(float metresPerSecond);
    bool ShowPursuitRewards(NativePackageRegistry& registry,NativeTextResources& text,
        const ai::NativePursuitSnapshot& result,std::span<const race::native::NativeCareerMilestone> awarded,
        std::span<const race::native::NativeCareerMilestone> milestones,std::string& error,
        const NativePursuitChallengeReward* challenge=nullptr,bool epic=false);
    void Pause();

    void Finish(std::span<const RaceResult>,bool timeExpired=false,bool speedtrap=false,unsigned failureHash=0,unsigned raceType=~0u,unsigned laps=1);
    void FinishTollbooth(std::span<const float> remaining,bool expired,float topSpeed,float averageSpeed,int trafficCollisions);
    void ShowCareerFinish(unsigned textureKey,bool rival,float elapsed,float remaining,float finishSpeed,float cash,
                          bool speedtrap=false,float speedtrapScore=0,unsigned raceMode=2);
    void ShowSpeedCamera(float metresPerSecond,int bounty);
    bool ResultsPauseSimulation() const {return ResultsActive() && (!speedCameraPhoto_ || finishCamera_);}
    bool PhotoFinishSummaryVisible() const {return careerFinish_ && finishSummary_;}
    bool OpenChallengePartsNotice(NativePackageRegistry& packages,std::string& error);
    bool PhotoFinishCameraRequested() const {return careerFinish_&&finishCamera_;}
    bool PhotoFinishCameraAdvancing() const {return PhotoFinishCameraRequested()&&!finishSummary_;}
    void SaveFailed();
    void Input(MainMenuEvent);
    void Advance(std::int32_t milliseconds);
    RaceScreenAction TakeAction();
    NativeSmsMailbox& Sms() {return sms_;}
    void StartSmsBackground() {Start(background_,backgroundEvents_);}
    bool Paused() const { return sms_.Active() || rewards_.Active() || mode_==Mode::Pause || mode_==Mode::Confirm || mode_==Mode::Options || mode_==Mode::Tuning; }
    const NativeRaceSettings& Settings() const {return optionsController_.Settings();}
    void SetSettings(const NativeRaceSettings& value) {optionsController_.SetSettings(value);}
    void BindCareerMilestones(std::span<const RaceHudMilestone> rows);
    void SetCameraModes(unsigned mask) {optionsController_.SetCameraModes(mask);}
    bool ReadStoredOptions(std::span<const std::uint8_t> bytes,unsigned player,std::string& error) {return optionsController_.ReadStoredOptions(bytes,player,error);}
    bool ReadProfileOptions(std::span<const std::uint8_t> bytes,unsigned player,std::string& error,bool defaultMetric=false) {pauseSettings_.ReadProfile(bytes);return optionsController_.ReadProfileOptions(bytes,player,error,defaultMetric);}
    bool TakeSettingsChanged() {const bool a=optionsController_.TakeSettingsChanged();const bool b=pauseSettings_.TakeBindingsChanged();return a||b;}
    NativeMenuControls* Controls(){return mode_==Mode::Options?pauseSettings_.Controls():nullptr;}
    void SetPauseRaceContext(int type,bool primary){pauseSettings_.SetRaceContext(type,primary);}
    void SetGamepadConnected(bool connected){pauseSettings_.SetGamepadConnected(connected);}
    std::span<const std::uint8_t> ControlProfile()const{return pauseSettings_.ControlProfile();}
    bool TakeBindingsReload(){return pauseSettings_.TakeBindingsReload();}
    bool BindingsReloadPending()const{return pauseSettings_.BindingsReloadPending();}
    bool CheckOptionsError(std::string& error)const{if(optionsError_.empty())return true;error=optionsError_;return false;}
    bool WriteProfileOptions(std::span<std::uint8_t> bytes,unsigned player,std::string& error) const {
        return pauseSettings_.WriteBindings(bytes,error)&&optionsController_.WriteProfileOptions(bytes,player,error);
    }
    bool PursuitRewardsActive() const { return rewards_.Active(); }
    bool ResultsActive() const { return mode_==Mode::Results || mode_==Mode::CareerFinish; }
    NativePackage* HudPackage() { return mode_==Mode::Inactive ? nullptr : &hud_; }
    // HUD feature selection rejects modal screens; the game HUD remains live
    // internally so returning to driving preserves its scripts and values.
    bool HudVisible() const {return !Paused()&&!ResultsActive();}
    void SelectHudFeatures(bool canShow) {hudFeatures_.Update(canShow);}
    bool HudFeaturesActive() const {return hudFeatures_.Active();}
    NativePackage* BackgroundPackage() {return mode_==Mode::CareerFinish || (mode_==Mode::Confirm&&confirmCareerFinish_)?nullptr:Paused()||ResultsActive()?&background_:nullptr;}
    NativePackage* PauseUnderDialogPackage() {
        if(challengePartsNotice_.Active())return &finish_;
        if(auto* p=sms_.ReaderBackground())return p;
        if(mode_==Mode::Tuning)return tuning_.UnderDialog();
        if(mode_==Mode::Options)return pauseSettings_.UnderDialog();
        return mode_==Mode::Confirm?(confirmCareerFinish_?&finish_:confirmResults_?&results_:&pause_):nullptr;
    }
    NativePackage* OverlayPackage();
    // Map rendered descendants to the actual attached control for mouse input.
    std::uint32_t ButtonGuid(std::uint32_t hit) const;
private:
    enum class Mode { Inactive, Race, Pause, Confirm, Results, CareerFinish, Options, Tuning };
    void Start(NativePackage&, FrontendEvents&);
    void SelectPause();
    unsigned PauseCount() const {return restrictedPause_?(restrictedFreeRoam_?3:2):(freeRoam_?3:canAbandonToFreeRoam_?5:4)+unsigned(tuningShown_);}
    bool TuningSelected()const{return tuningShown_&&!restrictedPause_&&selection_+2==PauseCount();}
    bool tuningShown_=false,tuningEnabled_=false;
    NativePerformanceTuning tuning_;
    bool canAbandonToFreeRoam_=false;
    bool safehouseInvitation_=false;
    bool restrictedPause_=false,restrictedFreeRoam_=false,restrictedChallenge_=false;
    void PublishPauseIcons();
    void Confirm(RaceScreenAction);
    void Accept();
    void Notifications();
    void PublishTollboothResults();
    void PublishSpeedtrapResults();
    void PublishRaceStatistics();
    std::vector<RaceResult> raceResults_;
    unsigned resultPage_=0,resultSelected_=0,resultRaceType_=0,resultLaps_=1;
    std::vector<RaceResult> speedtrapResults_;
    unsigned speedtrapPage_=0,speedtrapSelected_=0;
    void BindGaugeResources();
    void UpdateDragHud(const RaceHudState&);
    const NativePackage* dragHudSource_=nullptr,*singleHudSource_=nullptr;
    NativeHudFeatureState hudFeatures_;
    bool dragEnabled_=false;
    int dragShiftPending_=0,dragShiftResult_=0;
    std::vector<float> tollboothTimes_;
    float resultTopSpeed_=0,resultAverageSpeed_=0;
    int resultTrafficCollisions_=0;
    bool tollboothResults_=false,resultStatistics_=false,confirmResults_=false;
    void UpdateInfractions(unsigned mask);
    unsigned displayedInfractions_=0;
    struct PursuitBarArt {float centre=0,width=0;};
    std::array<PursuitBarArt,5> pursuitBarArt_{};
    bool pursuitCooldownVisible_=false;
    bool gameBreakerPresentation_=false;
    NativePackage hud_, pause_, results_, dialog_, options_, background_,finish_;
    // Materialized registry packages remain immutable resident templates.
    // Each overlay entry has the fresh runtime scripts/slots of a native open.
    const NativePackage *pauseSource_=nullptr,*resultsSource_=nullptr,
                        *dialogSource_=nullptr,*optionsSource_=nullptr,*backgroundSource_=nullptr,*finishSource_=nullptr;
    bool careerFinish_=false,confirmCareerFinish_=false,speedCameraPhoto_=false;
    bool finishCamera_=false,finishSummary_=false;
    unsigned finishStarted_=0,finishSummaryGroup_=0;
    FrontendEvents finishEvents_;
    NativeQuitDialog challengePartsNotice_;
    NativeRaceOptions optionsController_;
    NativePauseSettings pauseSettings_{optionsController_};
    std::string optionsError_;
    NativePursuitRewards rewards_;
    NativeSmsMailbox sms_;
    bool challengeRewards_=false;
    NativeMinimap minimap_;
    NativeMinimap* borrowedMinimap_=nullptr;
    float minimapOffset_=0;
    NativeMinimap& Map(){return borrowedMinimap_?*borrowedMinimap_:minimap_;}
    FrontendEvents hudEvents_, overlayEvents_, dialogEvents_, backgroundEvents_;
    NativeTextResources* text_=nullptr;
    Mode mode_=Mode::Inactive;
    unsigned selection_=0;
    RaceScreenAction action_=RaceScreenAction::None, pending_=RaceScreenAction::None;
    bool pursuitBoardVisible_=false,pursuitActive_=false;
    int pursuitCostMaximum_=0;
    int pursuitCostFrames_=0;
    bool pursuitCostVisible_=false;
    unsigned milestoneCount_=0;
    std::array<unsigned char,4> milestoneAlpha_{};
    unsigned splitScript_=0,noticePriority_=0,neighbourhoodName_=0;
    bool bustedMessageVisible_=false;
    bool tollboothVisible_=false;
    float gaugeRedlinePosition_=0;
    unsigned gaugeStyle_=0;
    unsigned gaugeLines_=0;
    bool hasInduction_=false;
    float previousNitrousCharge_=0;
    bool PublishRaceTime(float seconds,unsigned caption,const char* format,unsigned style,unsigned icon);
    unsigned displayedLap_=1;
    float displayedLapSeconds_=0;
    int leaderboardCountdown_=90;
    unsigned char leaderboardAlternate_=0;
    unsigned viewportWidth_=0,viewportHeight_=0;
    bool viewportApplied_=false;
    std::array<float,2> edgeOrigins_{};
    std::array<float,2> edgeOriginsY_{};
    std::array<unsigned,3> gaugeColours_{};
    bool yes_=false,accepting_=false,freeRoam_=false,career_=false;
};
}
