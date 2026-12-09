#include "game/input/native_drag_input.h"
#include "game/frontend/resources/native_hud_resources.h"
#include "game/time/native_real_time.h"
#include "game/race/session/native_grid_startup.h"
#include "game/race/status/race_loading_poll.h"
#include "game/render/resources/native_track_archive.h"
#include "game/race/session/native_career_intro.h"
#include "game/race/session/native_career_milestones.h"
#include "game/race/session/native_pursuit_challenge.h"
#include "game/frontend/career/milestone_icons.h"
#include "game/frontend/screens/native_pursuit_challenge_hud.h"
#include "game/race/session/native_lap_knockout.h"
#include "game/race/session/native_tollbooth.h"
#include "game/race/session/native_speedtrap.h"
#include "game/race/session/native_speedbreaker.h"
#include "game/ai/racing/native_drag_driver.h"
#include "game/car/powertrain/shift_event_sink.h"
#include "game/nis/native_activity_scene_renderer.h"
#include "game/nis/native_pursuit_moment.h"
#include "game/race/session/native_race_session.h"
#include "game/audio/speech/native_police_dispatch.h"
#include "game/race/session/native_career_final_pursuit.h"
#include "game/race/session/native_final_pursuit_start.h"
#include "game/race/racers/racer_gameplay.h"
#include "game/race/racers/racer_standings.h"
#include "game/car/physics/world_collision_numerics.h"
#include "game/math/legacy/lengthof.h"
#include "game/frontend/screens/native_pursuit_rewards.h"
#include <cstring>
#include "game/race/session/native_career_spawn.h"
#include "core/log.h"
#include "core/hash.h"
#include "core/config.h"
#include "platform/perf_capture.h"
#include <cstdlib>
#include <cstdio>
#include "game/math/scalar/random.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/precision_arithmetic.h"
#include "game/ai/racing/native_race_opponents.h"
#include "game/ai/navigation/native_traffic_population.h"
#include "game/ai/pursuit/native_police_population.h"
#include "game/sim/random.h"
#include "game/audio/vehicle/native_race_audio.h"
#include "game/audio/vehicle/native_race_sirens.h"
#include "game/audio/vehicle/native_helicopter_audio.h"
#include "game/car/render/native_helicopter_renderer.h"
#include "game/ai/pursuit/native_police_helicopter.h"
#include "game/audio/streams/native_moment_stream_audio.h"
#include "game/audio/effects/native_camera_sound_audio.h"
#include "game/audio/music/native_menu_music.h"
#include "game/audio/nis/native_nis_start_stream.h"
#include "game/camera/controllers/native_driving_camera.h"
#include "game/camera/controllers/native_pursuit_camera.h"
#include "game/camera/views/camera_frame.h"
#include "game/car/render/native_race_car_renderer.h"
#include "game/attrib/images/native_driving_attributes.h"
#include "game/frontend/garage/native_gauge_art.h"
#include "game/frontend/engine/native_frontend_frame.h"
#include "game/frontend/text/native_text_resources.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/frontend/widgets/native_race_countdown.h"
#include "game/render/resources/texture_archive.h"
#include "game/render/scene/native_race_world.h"
#include "game/render/scene/native_rear_view_layout.h"
#include "game/render/postprocess/native_pc_visual_treatment.h"
#include "platform/native_video_settings.h"
#include "game/render/postprocess/native_xbox_visual_treatment.h"
#include "game/render/lighting/native_sun_flare.h"
#include "game/render/scene/native_race_environment.h"
#include "game/race/routes/native_race_recovery.h"
#include "game/sim/clock.h"
#include "game/sim/native_scheduler.h"
#include "game/time/published_clock_ticks.h"
#include "platform/native_frontend_window.h"
#include "platform/framepacing.h"
#include "platform/render/native.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <limits>
#include <utility>
#include <unordered_map>
#include <atomic>
#include <chrono>

namespace nfs::race::native {
using namespace frontend::native;
using platform::frontend::Window;

namespace {
bool WorldTraceEnabled() {
    const char* value=std::getenv("ROCKPORT_WORLD_TRACE");
    return sizeof(void*)==8 && value && value[0] && std::strcmp(value,"0")!=0;
}
unsigned NextWorldTraceSession() {
    static std::atomic<unsigned> next{0};
    return ++next;
}
double WorldTraceMonotonicSeconds() {
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
void TraceFinishMatrix(unsigned session,unsigned frame,const char* kind,const float* m) {
    LogInfo("World finishMatrix: session=%u frame=%u kind=%s values=%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g",
        session,frame,kind,m[0],m[1],m[2],m[3],m[4],m[5],m[6],m[7],m[8],m[9],m[10],m[11],m[12],m[13],m[14],m[15]);
}
bool LoadCar(car::NativeRaceCarRenderer& renderer, Window& window,
             const std::filesystem::path& root, const NativePlayerCarRide& ride, const render::NativeRaceWorld& world,
             const render::TextureArchive& textures,std::string& error) {
    const auto lighting=world.VehicleLighting(&textures);
    return renderer.Load(window,root,ride.modelName,ride.parts,lighting,error);
}
bool VehicleInView(const std::array<float,16>& body,const std::array<float,3>& halfExtents,
                   const std::array<float,16>& viewProjection) {
    // Cull a box only when every corner is outside the same clip plane.
    float clipFromLocal[16];
    platform::render::MatrixMultiply(clipFromLocal,body.data(),viewProjection.data());
    unsigned outside=63;
    for(unsigned corner=0;corner<8 && outside;++corner){
        float local[4]{},clip[4];
        for(unsigned axis=0;axis<3;++axis)local[axis]=(corner&(1u<<axis))?halfExtents[axis]:-halfExtents[axis];
        local[3]=1;platform::render::Vec4Transform(clip,local,clipFromLocal);
        outside&=(clip[0]<-clip[3]) | ((clip[0]>clip[3])<<1) | ((clip[1]<-clip[3])<<2) |
                 ((clip[1]>clip[3])<<3) | ((clip[2]<0)<<4) | ((clip[2]>clip[3])<<5);
    }
    return outside==0;
}
bool DrawCar(car::NativeRaceCarRenderer& renderer, Window& window, const car::NativeDrivingVehicle& vehicle,
             const camera::NativeDrivingCamera& camera, std::string& error, unsigned extraLights=0) {
    const auto& state=vehicle.State();
    std::array<car::NativeVehicleMatrix,9> frames;
    frames[0]=state.body;
    std::copy(state.wheels.begin(),state.wheels.end(),frames.begin()+1);
    std::copy(state.brakes.begin(),state.brakes.end(),frames.begin()+5);
    return renderer.Render(window,frames,camera.View().data(),camera.ViewProjection().data(),camera.Eye().data(),error,state.wheelAnchors,state.modelPivot,state.lightFlags|extraLights,0,vehicle.ZoneDamage());
}
}
struct NativeRaceSession::State {
    std::filesystem::path root;
    NativeCareerIntroSettings intro;
    std::unique_ptr<NativeCareerScriptedExit> scriptedExit;
    std::unique_ptr<NativeCareerFinalPursuit> finalPursuit;
    std::unique_ptr<nis::NativeActivitySceneRenderer> finalScene;
    bool finalDestination=false;
    std::vector<unsigned> finalCalls;
    audio::NativeNisCountdownAudio finalCallAudio;
    bool finalCallActive=false;
    unsigned finalCallLanguage=0;
    std::unique_ptr<NativeCareerSafehouseDrive> safehouseDrive;
    NativeSafehouseZones safehouseZones;
    unsigned safehouseArrival=0;
    NativeRaceLaunch launch;
    std::optional<float> authoredSkyPhase;
    std::optional<float> authoredRainChance;
    std::string playerName;
    std::vector<std::string> opponentNames;
    NativePackageRegistry* packages{};
    NativeTextResources* text{};
    render::TextureArchive* textures{};
    const NativePlayerCarCatalog* catalog{};
    world::NativeRoadNetwork roads;
    NativeRaceRoute route;
    NativeRaceProgress progress;
    NativeRaceRecovery recovery;
    render::NativeRaceWorld world;
    render::NativePcVisualTreatment treatment;
    render::NativeXboxVisualTreatment xboxTreatment;
    render::NativeSunFlare sunFlare;
    ai::NativeRaceOpponents opponents;
    std::unique_ptr<NativeLapKnockout> knockout;
    std::unique_ptr<NativeTollbooth> tollbooth;
    std::unique_ptr<NativeSpeedtrap> speedtrap;
    std::unique_ptr<ai::NativeDragDriver> drag;
    bool dragTotalled=false;
    bool fieldDirty=true;
    ai::NativeTrafficPopulation traffic;
    bool trafficEnabled=false;
    bool racePatrols=false;
    bool pursuitRace=false;
    bool showSafehouseOnMap=false;
    unsigned mapCategories=0;
    bool optionsChanged=false;
    bool milestonesLoaded=false;
    std::vector<NativeCareerSpeedCamera> speedCameras;
    std::optional<NativeCareerSpeedCamera> photographedCamera;
    float photographedSpeed=0;
    bool speedCameraSaveRequested=false;
    frontend::native::NativePerformanceSettings performanceTuning;
    bool performanceTuningLoaded=false;
    unsigned optionsPlayer=0;
    ai::NativePolicePopulation police;
    std::unique_ptr<NativePursuitChallenge> pursuitChallenge;
    std::vector<car::NativeDrivingVehicle*> patrolVehicles;
    unsigned policeRevision=0,trafficRevision=0;
    std::unordered_map<const car::DrivingState*,float> policeLightPhases;
    std::unordered_map<unsigned,std::unique_ptr<car::NativeRaceCarRenderer>> trafficRenderers;
    car::NativeDrivingVehicle player;
    car::DrivingPose playerGrid;
    bool startupNisCompletionQueued=false;
    std::vector<car::NativeDrivingVehicle*> field;
    audio::NativeRaceSirens sirens;
    std::shared_ptr<audio::NativeHelicopterAudio> helicopterAudio;
    car::NativeHelicopterRenderer helicopterRenderer;
    audio::NativeMomentStreamAudio momentAudio;
    audio::NativePoliceDispatch* dispatchSpeech=nullptr;
    bool dispatchPursuitRace=false,dispatchDDay=false;
    std::vector<std::array<float,3>> collisionPositions;
    audio::NativeRaceAudio engineAudio;
    audio::NativeCameraSoundAudio cameraAudio;
    bool pursuitMusicStarted=false;
    bool musicPathResetPending=false;
    ai::NativePursuitPhase musicPursuitPhase=ai::NativePursuitPhase::Idle;
    // SpeechFlowController70D880 and CreateSlotRecord82C880 start at zero.
    // Subsequent Control values belong to the speech flow, never police heat.
    std::int8_t pursuitMusicControl=0;
    audio::NativeNisCountdownAudio countdownAudio;
    car::NativeRaceCarRenderer playerRenderer;
    std::vector<std::unique_ptr<car::NativeRaceCarRenderer>> opponentRenderers;
    camera::NativeDrivingCamera camera;
    frontend::native::NativeHudResources hudResources;
    frontend::native::NativeGaugeLayout hudGauge;
    unsigned publishedHudGeneration=0;
    NativeRaceScreens screens;
    NativeRaceCountdown countdown;
    render::NativeRearViewLayout rearViewLayout;
    std::unique_ptr<nis::NativeActivitySceneRenderer> startupScene;
    std::string startupNis;
    NativeGridStartup gridStartup;
    bool started{};
    int pendingPlayerShift=0;
    input::native::NativeDragInput dragInput;
    bool tollboothTutorialPending=false;
    FrontendFrame hud,overlay,globalLayer,modalBackground,pauseUnderDialog;
    std::optional<NativePackage> worldFade;
    bool movieFadePending=false;
    bool SelectWorldFade(unsigned script,std::string& error);
    bool RenderWorldFade(Window&,unsigned milliseconds,std::string& error);
    frontend::native::NativePackage bustedOverlay;
    frontend::native::FrontendEvents bustedEvents;
    bool bustedOverlayStarted=false,arrestPresented=false,abandonBustedRace=false;
    std::unique_ptr<nis::NativeActivitySceneRenderer> arrestScene;
    nis::NativePursuitMoment pursuitMoment;
    std::optional<nis::NativeActivityScene> finishCamera;
    std::string finishCameraName;
    bool challengePartsNoticePending=false,challengePartsAward=false;
    std::unique_ptr<NativeFinalPursuitStart> finalStart;
    bool StartupCameraActive()const{return finalStart&&finalStart->Active();}
    std::string pursuitCameraError;
    void RequestPursuitCamera() {
        // AIPursuit::AttachTargetVehicle ->471BF0, before pursuit resets.
        camera::NativePursuitCameraAdmission gate;
        gate.iceActive=bool(startupScene)||StartupCameraActive()||pursuitMoment.Active()||bool(finishCamera);
        gate.momentsAllowed=screens.Settings().gameplay[1]!=0;
        gate.cinematicActive=bool(arrestScene)||bool(finalScene)||bool(safehouseDrive)||bool(scriptedExit);
        gate.raceParameters=!FreeRoam();gate.pursuitRace=pursuitRace;
        gate.raceClock=elapsed;gate.dragster=player.DragsterEnabled();gate.playerOwner=true;
        camera.RequestPursuitCamera(gate,this,[](void* context){
            auto& owner=*static_cast<State*>(context);
            owner.momentAudio.EndGameplayMoment(owner.root,owner.player.Attributes(),owner.pursuitCameraError);
        });
    }
    sim::Scheduler scheduler{};
    unsigned simulationRate=0;
    std::vector<render::DrivingShadowCaster> shadowCars;
    float elapsed{}, lapStart{};
    std::vector<std::vector<float>> splitMarks;
    std::vector<int> splitProgress;
    std::vector<bool> splitChanged;
    bool splitPending=false;
    double nextTrace{};
    bool trace = std::getenv("ROCKPORT_RACE_TRACE") != nullptr;
    bool worldTrace = WorldTraceEnabled();
    unsigned worldTraceSession=worldTrace?NextWorldTraceSession():0;
    unsigned worldTraceSample=0;
    unsigned worldTraceMusicSample=0;
    std::array<float,16> unplacedFinishView{};
    unsigned perfFrameStamp=0;
    unsigned worldTraceFrame=0,worldTraceStep=0;
    double worldTraceSeconds=0,nextWorldTrace=0;
    std::vector<float> finishTimes;
    bool observeOpponentWinner=false;
    std::optional<NativeRaceCompletion> opponentFinishRating;
    bool returning{};
    bool freeRoamTransition=false;
    NativeSpeedbreaker speedbreaker{player};
    unsigned appliedCamera=2;
    NativeRaceMeasurements statistics;
    std::vector<NativeRaceMeasurements> opponentStatistics;
    std::vector<car::NativeDrivingVehicle*> resultVehicles;
    bool OrdinaryRaceStatistics()const{return !OpenWorld() && launch.event.type<=3;}
    NativeRaceMeasurements& Measurements(unsigned racer){return racer?opponentStatistics.at(racer-1):statistics;}
    void ObserveResultStatistics(float dt) {
        if(!OrdinaryRaceStatistics())return;
        std::array<unsigned,16> order{};
        const unsigned count=opponents.Count()+1;
        for(unsigned i=0;i<count;++i)order[i]=i;
        const auto progressAt=[&](unsigned i)->const NativeRaceProgress&{return i?opponents.Progress(i-1):progress;};
        std::stable_sort(order.begin(),order.begin()+count,[&](unsigned a,unsigned b){
            if(knockout)return knockout->Position(a)<knockout->Position(b);
            const auto& first=progressAt(a);const auto& second=progressAt(b);
            if(first.finished!=second.finished)return first.finished;
            if(first.finished)return (a?finishTimes[a-1]:elapsed)<(b?finishTimes[b-1]:elapsed);
            return first.distance>second.distance;
        });
        const auto trafficCars=std::span(field).subspan(1+ActiveOpponents(),traffic.Count());
        for(unsigned place=0;place<count;++place){
            const unsigned racer=order[place];auto& measured=Measurements(racer);
            if(measured.Record().finished || measured.Record().stopFlags[0] ||
                measured.Record().stopFlags[1] || measured.Record().stopFlags[2])continue;
            const auto& current=progressAt(racer);const auto& vehicle=*resultVehicles[racer];
            if(racer)measured.Observe(vehicle.State().velocity,dt,elapsed);
            if(racer && current.lap>unsigned(measured.Record().lapIndex))measured.CompleteLap(elapsed);
            if(!vehicle.SimplePhysicsActive())for(const auto& event:vehicle.ShiftEvents())
                if(event.kind==car::ShiftEventKind::PerfectShift)measured.PerfectShift();
            // AIPerpVehicle4299B0 -> RecordInsuranceClaim429DE3: only the
            // responsible racer and a real traffic-AI peer receive this count.
            if(!vehicle.SimplePhysicsActive())for(const auto& event:vehicle.CollisionEvents()){
                if((event.flags&7u)!=1u || event.firstIdentity!=vehicle.CollisionIdentity() ||
                    !(math::LengthOf_410180(event.normalVelocity.values)>4.0))continue;
                const bool trafficPeer=std::any_of(trafficCars.begin(),trafficCars.end(),[&](const auto* other){
                    return other->CollisionIdentity()==event.secondIdentity;
                });
                if(!trafficPeer)continue;
                const bool atFault=math::WithPrecision([&]<class Real>(){
                    const auto dot=[&](const float* velocity){const auto* normal=event.normal.values;
                        return Real(normal[2])*Real(velocity[2])+Real(normal[1])*Real(velocity[1])+Real(normal[0])*Real(velocity[0]);};
                    return dot(event.secondVelocity.values)<-dot(event.firstVelocity.values);
                });
                if(atFault)measured.TrafficClaim();
            }
            const unsigned failure=drag?(vehicle.EngineBlown()?2u:vehicle.DragsterTotalled()?1u:0u):0u;
            measured.ObserveProgress(place+1,current.fraction,current.lap,current.finished,
                knockout && knockout->Eliminated(racer),failure);
        }
        if(observeOpponentWinner && order[0] && Measurements(order[0]).Record().finished && !statistics.Record().finished)
            ObserveOpponentWinner();
    }
    void ObserveOpponentWinner() {
        // NotifyFinished6119F0 sorts the field and calls AdjustPostRaceRating5FF2E0
        // for the first AI finisher while the player's distance is still live.
        auto& snapshot=opponentFinishRating.emplace();
        snapshot.mode=launch.mode;snapshot.event=launch.event;
        snapshot.initialRating=launch.adaptiveDifficulty;snapshot.routeLength=route.Length();
        snapshot.position=unsigned(statistics.Record().position);
        for(unsigned i=0;i<=opponents.Count();++i){
            const auto& racer=Measurements(i).Record();
            snapshot.racers.push_back({unsigned(racer.position),racer.distancePercent,
                i==0,racer.finished!=0,racer.stopFlags[0]!=0,0});
        }
        observeOpponentWinner=false;
    }
    std::optional<NativeRaceCompletion> completion;

    bool FreeRoam() const { return launch.mode==NativeDriveMode::FreeRoam; }
    bool SafehouseEligible() const {
        const auto phase=police.Pursuit().phase;
        return FreeRoam()&&started&&!safehouseDrive&&!scriptedExit&&!startupScene&&!arrestScene&&
            !StartupCameraActive()&&!pursuitMoment.Active()&&!worldFade&&!returning&&!player.PlayerAIControlled()&&
            phase!=ai::NativePursuitPhase::Pursuit&&phase!=ai::NativePursuitPhase::Busted;
    }
    bool CanAbandonToFreeRoam() const {
        if(launch.mode!=NativeDriveMode::CareerRace || launch.careerBin>15 ||
           launch.event.type<0 || launch.event.type>5 ||
           launch.event.eventHash==HashString("1.8.1"))return false;
        const auto& attributes=route.Attributes();
        const auto* event=attributes.image.Find(0x5cea9d46u,launch.event.collectionKey);
        return event && !attributes.Flag(*event,0x4393f69bu);
    }
    bool BeginHudResources(std::string& error) {
        screens.SetHudMinimap(nullptr);publishedHudGeneration=0;
        return hudResources.Begin({root,OpenWorld()?std::string{}:launch.event.eventId,hudGauge,bool(drag),player.HasInduction()},error);
    }
    bool PollHudResources(Window& window,std::string& error) {
        if(!hudResources.Begun())return true;
        if(!hudResources.Poll(*screens.HudPackage(),*textures,window.Device(),error))return false;
        if(hudResources.Ready()&&publishedHudGeneration!=hudResources.Generation()) {
            if(!screens.ConfigureGauge(hudGauge.style,hudGauge.ceiling,hudResources.Textures(),window.Device(),root,error,
                hudGauge.redlinePosition,player.HasInduction(),bool(drag),hudGauge.dragRedlinePosition))return false;
            screens.SetHudMinimap(hudResources.Minimap());screens.SetMinimapFacilityMask(mapCategories);
            publishedHudGeneration=hudResources.Generation();
        }
        return true;
    }
    bool HudReady()const {return hudResources.Ready()&&publishedHudGeneration==hudResources.Generation();}
    bool DrainGridStartup(std::string& error) {
        return gridStartup.Drain([&](NativeGridStartup::Event event) {
            if(event==NativeGridStartup::Event::NISComplete) {
                if(drag){
                    // MActivityComplete is collected before dynamics and drained
                    // after the same live body's task, not in the NIS renderer.
                    dragInput={};
                    playerGrid={player.State().body,player.State().velocity};
                    opponents.SaveStartPositions();
                    const car::DrivingWorld world{this->world.Scene(),this->world.Collision()};
                    for(auto* vehicle:resultVehicles)if(vehicle){
                        const car::DrivingPose saved{vehicle->State().body,vehicle->State().velocity};
                        if(!vehicle->RestoreStartPosition(saved,vehicle->State().speed,world,error))return false;
                    }
                    for(auto* vehicle:resultVehicles)if(vehicle)vehicle->SetStaging(true);
                    gridStartup.Started();return true;
                }
                // intronis.niscomplete -> EChangeState -> prerace.stateenter:
                // NotifyScriptWhenLoaded5EEA60 arms the ordinary readiness poll.
                gridStartup.ArmLoading();return true;
            }
            // prerace.loadingcomplete -> ScriptRaceStartup60DBD0, followed
            // by Lua staging. The new action keeps its vehicle task clock.
            if(!opponents.StartGridRace(error))return false;
            for(auto* vehicle:resultVehicles)if(vehicle)vehicle->SetStaging(true);
            if(!BeginHudResources(error))return false;
            countdown.Start();engineAudio.ChannelFlag(true,8);gridStartup.Started();
            if(worldFade){
                const auto* surface=worldFade->FindHash(0x027ff2dcu);
                if(surface&&surface->currentScriptHash==0x5079c8f8u&&
                   !SelectWorldFade(0x0161a918u,error))return false;
            }
            return true;
        });
    }
    void PollGridLoading() {
        struct Readiness {
            State& state;
            bool HasUnreadyAudible(){return !state.engineAudio.Loaded();}
            bool HasUnreadyRenderable(){
                if(!state.playerRenderer.Loaded()||state.opponentRenderers.size()!=state.opponents.Count())return true;
                for(const auto& renderer:state.opponentRenderers)if(!renderer||!renderer->Loaded())return true;
                return false;
            }
            bool StockCarsStopped(){
                // The original slot5C tests asset loading, not physical speed.
                for(const auto* vehicle:state.resultVehicles)if(vehicle&&vehicle->GameBreakerRejected(2))return false;
                return true;
            }
            // NativeRaceWorld completes each archive/collision load synchronously.
            bool LoadingInProgress(){return !state.world.Loaded();}
            bool LoadPending(){return !state.world.Loaded();}
            bool ListenerBusy(){return state.police.AuthoredPursuitPending();}
            void PostLoadingComplete(){state.gridStartup.PostLoadingComplete();}
        } ready{*this};
        PollRaceLoading(gridStartup.LoadingArmed(),ready);
    }
    void CommitFreeRoam() {
        gridStartup={};
        // basicrace.abandoned -> AbandonRace60DEB0 -> done -> SetRoaming5FE3E0.
        // Keep the physical player, traffic and police owners, including the
        // current pursuit. Only the race's characters and progress are retired.
        field.clear();resultVehicles.clear();collisionPositions.clear();
        opponents.Clear();opponentRenderers.clear();
        observeOpponentWinner=false;opponentFinishRating.reset();
        finishTimes.clear();opponentStatistics.clear();
        splitMarks.clear();splitProgress.clear();splitChanged.clear();splitPending=false;
        knockout.reset();tollbooth.reset();speedtrap.reset();drag.reset();
        player.EnableDragster(false);
        progress={};completion.reset();dragTotalled=false;pendingPlayerShift=0;
        countdownAudio.Stop();tollboothTutorialPending=false;
        intro={};authoredRainChance.reset();authoredSkyPhase.reset();
        launch.mode=NativeDriveMode::FreeRoam;
        launch.event={};launch.opponents=launch.laps=0;
        launch.engagePursuit=false;launch.cops=true;
        launch.spawn=car::DrivingPose{player.State().body,player.State().velocity};
        pursuitRace=false;
        police.SetInfractionReporting(true);
        racePatrols=false;started=true;returning=false;fieldDirty=true;
        screens.SetHudMinimap(nullptr);
        screens.BeginRace(true,true,false);
        milestonesLoaded=false;freeRoamTransition=true;
    }
    bool AbandonToFreeRoam(Window& window,std::string& error) {
        if(!CanAbandonToFreeRoam()){error="career race cannot return to free roam";return false;}
        // Do not call Start/Initialize on the retained player's physical owner.
        // Cops disabled by this race need an owner; an existing pursuit keeps
        // its vehicles, timers, heat and outcome throughout the handover.
        if(!racePatrols) {
            if(!police.Initialize(root,launch.ride,error,launch.careerBin))return false;
            helicopterAudio=std::make_shared<audio::NativeHelicopterAudio>();
            if(!helicopterAudio->Load(root,error)||
               !helicopterRenderer.Load(window,root,world.VehicleLighting(textures),error))return false;
            helicopterAudio->SetVolumes(screens.Settings().audioGains);
            engineAudio.AttachHelicopterPlayback(helicopterAudio);
        }
        if(!police.LeaveRace(error))return false;
        if(!trafficEnabled) {
            if(!traffic.Initialize(root,1.f,error))return false;
            trafficEnabled=true;
        } else traffic.LeaveRace();
        std::vector<render::NativeSceneryGroupRequest> barriers;
        const auto& attributes=route.Attributes();
        for(const auto& bin:attributes.image.collections) {
            if(bin.owner!=0x5cea9d46u || attributes.Number(bin,0x6ce23062u)!=launch.careerBin)continue;
            unsigned races=0;attributes.Value(bin,0xa7ef40efu,0,&races);
            if(!races)continue;
            unsigned count=0;attributes.Value(bin,0xe244f26bu,0,&count);
            for(unsigned i=0;i<count;++i) {
                const auto cell=attributes.Value(bin,0xe244f26bu,i);
                const auto name=attributes.image.String(attributes.image.Pointer(cell));
                if(name.empty()){error="invalid career bin barrier name";return false;}
                const bool prefix=name.front()=='*';
                barriers.push_back({name.substr(prefix?1:0),prefix});
            }
            break;
        }
        frontend::native::NativeGaugeLayout gauge;
        const auto* ride=catalog->FindRecord(launch.ride.recordKey);
        const NativePlayerCarRide* gaugeRide=ride;
        if(!gaugeRide)gaugeRide=&launch.ride;
        if(!frontend::native::ReadNativeGaugeLayout(root,*gaugeRide,ride?&ride->hudParts:nullptr,gauge,error))return false;
        hudGauge=gauge;
        screens.SetGaugeColours(gauge.colours);
        if(!world.LeaveRace(barriers,error))return false;
        // LeaveRace resets the rain override, allowing the live weather owner.
        world.SetRainChance(1.f);
        const car::DrivingPose current{player.State().body,player.State().velocity};
        if(!recovery.InitializeFreeRoam(current,error))return false;
        CommitFreeRoam();
        if(!BeginHudResources(error)||!RefreshTraffic(window,error)||!ApplySettings(error))return false;
        screens.SetMinimapFacilityMask(mapCategories);
        if(trace)LogInfo("Native career race abandoned: retained car=%s pos=%.3f,%.3f,%.3f pursuit=%u cops=%u",
            launch.ride.modelName.c_str(),player.State().body[12],player.State().body[13],
            player.State().body[14],unsigned(police.Pursuit().phase),police.Count());
        return true;
    }
    bool PursuitChallenge()const{return launch.mode==NativeDriveMode::ChallengeSeries&&launch.event.type==8;}
    bool FinalPursuit()const{return launch.mode==NativeDriveMode::CareerRace&&launch.event.type==8;}
    bool OpenWorld()const{return FreeRoam()||PursuitChallenge()||FinalPursuit();}
    render::NativeVisualTreatmentSubject TreatmentSubject()const{
        // The script sets the perpetrator heat on first ground attachment.
        // During loading the requested roster already has its target level.
        const float heat=police.AuthoredPursuitPending()?police.Pursuit().heat:police.Heat();
        return {render::NativeVisualTreatmentPerpetrator{heat,police.PursuitActive()},
                player.VisualNitrousActive(),speedbreaker.RecoveringTime()};
    }
    bool PoliceActive()const{return racePatrols||(OpenWorld()&&!safehouseDrive);}
    bool RaceBusted()const{return !FreeRoam() && PoliceActive() &&
        !(finalPursuit&&(finalPursuit->Ending()||finalPursuit->Won())) &&
        police.Pursuit().phase==ai::NativePursuitPhase::Busted;}
    unsigned SplitDivisor() const {
        return launch.event.type==0 || launch.event.type==4 ? 25u :
            launch.event.type==1 || launch.event.type==3 ? 50u : 0u;
    }
    int SplitProgress(const NativeRaceProgress& value) const {
        return math::WithPrecision([&]<class Real>() {
            const float percent=math::StoreCalculation32(Real(value.fraction)*Real(100));
            return math::IntegerConversion::ToInt32(math::IntegerFloatProduct<Real>(int(route.Laps()),percent));
        });
    }
    void ObserveSplits() {
        const auto divisor=SplitDivisor();
        if(FreeRoam() || !divisor)return;
        const unsigned count=opponents.Count()+1;
        if(splitMarks.size()!=count) {
            splitMarks.assign(count,std::vector<float>(route.Laps()*100/divisor+1));
            splitProgress.assign(count,0);splitChanged.assign(count,false);
        }
        // LeaderBoard::SetRacerProgress5689C0 records actual elapsed times at
        // integer progress marks. A skipped bucket does not invent a crossing.
        for(unsigned racer=0;racer<count;++racer) {
            const auto& value=racer?opponents.Progress(racer-1):progress;
            const int current=SplitProgress(value);
            if(value.fraction>0 && value.fraction<1 && current>splitProgress[racer] && current%int(divisor)==0) {
                const unsigned index=unsigned(current)/divisor;
                if(index<splitMarks[racer].size() && splitMarks[racer][index]==0) {
                    splitMarks[racer][index]=elapsed;splitChanged[racer]=true;
                }
            }
            splitProgress[racer]=current;
        }
    }
    void PublishSplits(std::span<const RaceHudEntrant> entrants) {
        if(FreeRoam() || entrants.size()<2 || splitMarks.empty())return;
        const auto player=std::find_if(entrants.begin(),entrants.end(),[](const auto& e){return e.player;});
        if(player==entrants.end())return;
        const bool leading=player->position==1;
        const auto& rival=leading?entrants[1]:entrants[0];
        const unsigned leader=leading?0:rival.opponentIndex+1;
        const unsigned other=leading?rival.opponentIndex+1:0;
        if(other>=splitChanged.size() || leader>=splitMarks.size())return;
        splitPending=splitPending||splitChanged[other];
        std::fill(splitChanged.begin(),splitChanged.end(),false);
        if(screens.Settings().splitTime==4){splitPending=false;return;}
        if(!splitPending)return;
        const auto& value=other?opponents.Progress(other-1):progress;
        const unsigned index=unsigned(std::max(0,SplitProgress(value)))/SplitDivisor();
        if(index>=splitMarks[other].size() || !splitMarks[other][index] || !splitMarks[leader][index])return;
        const float gap=math::WithPrecision([&]<class Real>() {
            return math::StoreCalculation32(Real(splitMarks[other][index])-Real(splitMarks[leader][index]));
        });
        if(screens.PublishSplitTime(gap,leading))splitPending=false;
    }
    // basicrace's PlayerBusted suppresses the ordinary race-over transition.
    // Final busted delivery owns the NIS and the restricted pause instead.
    bool RaceOver() const {return !RaceBusted() && (progress.finished || (knockout && knockout->Eliminated(0)) ||
        (finalPursuit&&finalPursuit->Won()) ||
        (tollbooth && tollbooth->Expired()) || (pursuitChallenge&&pursuitChallenge->Done()) || (drag && (dragTotalled || player.EngineBlown())));}
    unsigned ActiveOpponents() const {
        unsigned count=0;
        for(unsigned i=0;i<opponents.Count();++i)count+=!opponents.Eliminated(i);
        return count;
    }

    bool PreparePopulationCar(Window& window,const NativePlayerCarRide& ride,std::string& error) {
        if(trafficRenderers.contains(ride.physicsKey))return true;
        auto renderer=std::make_unique<car::NativeRaceCarRenderer>();
        if(!LoadCar(*renderer,window,root,ride,world,*textures,error))return false;
        trafficRenderers.emplace(ride.physicsKey,std::move(renderer));
        return true;
    }

    bool RefreshTraffic(Window& window,std::string& error) {
        if(!fieldDirty && trafficRevision==traffic.Revision() && policeRevision==police.Revision())return true;
        field.clear();field.push_back(&player);opponents.AppendVehicles(field);
        const std::size_t racingEnd=field.size();
        traffic.AppendVehicles(field);
        const std::size_t trafficEnd=field.size();
        police.AppendVehicles(field);
        if(opponents.Count()!=0) {
            std::vector<ai::NativeRaceAvoidableVehicle> avoidables;
            avoidables.reserve(field.size());
            for(std::size_t index=0;index<field.size();++index) {
                // Original PVehicle classes: player0, racer3, traffic1, cop2.
                const unsigned driverClass=index==0?0:index<racingEnd?3:index<trafficEnd?1:2;
                avoidables.push_back({field[index],driverClass});
            }
            opponents.SetAvoidableVehicles(avoidables);
        }
        collisionPositions.resize(field.size());
        patrolVehicles.clear();police.AppendVehicles(patrolVehicles);
        traffic.SetExternalVehicles(patrolVehicles);
        std::erase_if(trafficRenderers,[&](const auto& pair){
            if(trafficEnabled && traffic.ModelEligible(pair.first))return false;
            if(PoliceActive() && police.GroundModelEligible(pair.first))return false;
            for(unsigned i=0;i<traffic.Count();++i)if(traffic.Ride(i).physicsKey==pair.first)return false;
            for(unsigned i=0;i<police.Count();++i)if(police.Ride(i).physicsKey==pair.first)return false;
            return true;
        });
        for(unsigned i=0;i<traffic.Count()+police.Count();++i){
            const auto& ride=i<traffic.Count()?traffic.Ride(i):police.Ride(i-traffic.Count());
            if(!PreparePopulationCar(window,ride,error))return false;
        }
        trafficRevision=traffic.Revision();policeRevision=police.Revision();fieldDirty=false;return true;
    }

    bool RestartDrag(Window& window,std::string& error) {
        // RestartRaceEvent6307F0 -> basicrace.prerace restores saved starting
        // positions. It does not construct another race or replay IntroNis03.
        speedbreaker.Cancel();
        momentAudio.Stop();
        cameraAudio.Release();
        if(!momentAudio.Initialize(root,error))return false;
        countdownAudio.Stop();
        // A completed run may have streamed away from the saved grid. Admit
        // its collision packs before PlaceOnGround queries those positions.
        const std::array<float,3> gridPosition{playerGrid.transform[12],playerGrid.transform[13],playerGrid.transform[14]};
        if(!world.UpdateCollisionPositions(std::span(&gridPosition,1),error))return false;
        if(!world.RestoreRaceScenery(window,error))return false;
        traffic.Flush();
        const car::DrivingWorld drivingWorld{world.Scene(),world.Collision()};
        if(!player.Initialize(root,launch.playerCarKey,playerGrid,error,launch.ride.modelName,
                launch.ride.hasUpgradePackage?std::span<const unsigned>(launch.ride.upgrades):
                std::span<const unsigned>{},false,car::DrivingSuspension::Racer,launch.playerUpgradeShares) || !player.PlaceOnGround(drivingWorld,error) ||
           !opponents.RestartDrag(drivingWorld,error))return false;
        player.EnableDragster(true,true);
        dragInput={};startupNisCompletionQueued=false;gridStartup=NativeGridStartup{};
        drag=std::make_unique<ai::NativeDragDriver>();
        if(!drag->Initialize(route,player,error))return false;
        const car::DrivingPose initial{player.State().body,player.State().velocity};
        if(!recovery.Initialize(route,initial,error))return false;
        progress.Reset();
        if(!progress.Update(route,player.State().body.data()+12,error))return false;
        elapsed=lapStart=0;nextTrace=0;
        const auto& attributes=route.Attributes();
        const auto* event=attributes.image.Find(0x5cea9d46u,launch.event.collectionKey);
        observeOpponentWinner=launch.mode==NativeDriveMode::CareerRace && event && !attributes.Flag(*event,0x40f9929fu);
        opponentFinishRating.reset();
        finishTimes.assign(opponents.Count(),0);
        statistics={};opponentStatistics.assign(opponents.Count(),{});
        splitMarks.clear();splitProgress.clear();splitChanged.clear();splitPending=false;
        completion.reset();dragTotalled=false;returning=false;started=false;pendingPlayerShift=0;
        scheduler.ResetClock(std::bit_cast<unsigned>(copy::publishedWallClockTicks));
        resultVehicles.clear();resultVehicles.push_back(&player);opponents.AppendVehicles(resultVehicles);
        fieldDirty=true;
        if(!RefreshTraffic(window,error))return false;
        screens.SetHudMinimap(nullptr);
        screens.BeginRace(false,launch.mode==NativeDriveMode::CareerRace,true);
        if(!BeginHudResources(error))return false;
        screens.SetCanAbandonToFreeRoam(CanAbandonToFreeRoam());
        if(!countdown.BindPackage(*screens.HudPackage(),error))return false;
        // Restart restores the saved NIS endpoint and re-enters prerace.
        for(auto* vehicle:resultVehicles)if(vehicle)vehicle->SetStaging(true);
        countdown.Start();engineAudio.ChannelFlag(true,8);camera.LookBack(false);camera.Reset();
        if(!ApplySettings(error))return false;
        engineAudio.Pause(false);
        musicPathResetPending=true;
        LogInfo("Native Drag restarted: car=%s opponents=%u spawn=%.3f,%.3f,%.3f",
            launch.ride.modelName.c_str(),opponents.Count(),player.State().body[12],
            player.State().body[13],player.State().body[14]);
        return true;
    }

    audio::NativePlayerSoundFrame PlayerSoundFrame() {
        audio::NativePlayerSoundFrame frame;
        frame.engine=player.SoundEngine();
        frame.wheels=player.SoundWheels(world.Collision());
        // EAXSound StartNewGamePlay: no race ->7, drag ->2, type8 ->6,
        // other races ->5; the actual Speedbreaker owner switches to10.
        frame.mode=speedbreaker.Active()?10u:FreeRoam()?7u:launch.event.type==2?2u:launch.event.type==8?6u:5u;
        frame.speechRequest=finalCallActive?0xccu:dispatchSpeech?dispatchSpeech->CurrentRequest():0;
        frame.speechLevel=dispatchSpeech?dispatchSpeech->RequestLevel():0;
        frame.speechStreamPlaying=finalCallAudio.IsPlaying()||(dispatchSpeech&&dispatchSpeech->StreamPlaying());
        frame.common=&momentAudio.MixParameters();
        frame.breaker=[this](bool enabled,std::string& failure) {
            const int phase=police.PursuitSoundPhase();
            return momentAudio.GameBreaker(root,enabled,screens.Settings().audioGains[3]>0&&(phase==0||phase==1),player.Attributes(),failure);
        };
        return frame;
    }
    bool AdvancePlayerSound(unsigned milliseconds,std::string& error) {
        return engineAudio.UpdatePlayerSound(float(milliseconds)/1000.f,player.State(),PlayerSoundFrame(),error) &&
            cameraAudio.Pump(engineAudio.CommonCameraLevel(),error);
    }
    bool ApplySettings(std::string& error) {
        if(performanceTuningLoaded){
            if(performanceTuning.offset!=~std::size_t{})player.SetTunings(performanceTuning.presets[performanceTuning.preset]);
            else player.ClearTunings();
            const bool career=launch.mode==NativeDriveMode::CareerRace||FreeRoam();
            const bool shown=career?launch.careerBin<=15:
                launch.mode==NativeDriveMode::QuickRace&&launch.event.type!=4;
            screens.SetPerformanceTuningAccess(shown,performanceTuning.Available());
        }
        const auto& settings=screens.Settings();
        player.SetVisualDamageEnabled(settings.gameplay[2]!=0);
        // Initial ApplySettings precedes resultVehicles, but rivals already exist.
        if(opponents.Count()){
            std::vector<car::NativeDrivingVehicle*> rivals;rivals.reserve(opponents.Count());
            opponents.AppendVehicles(rivals);
            for(auto* rival:rivals)rival->SetVisualDamageEnabled(settings.gameplay[2]!=0);
        }
        if(settings.camera!=appliedCamera) {
            if(!camera.Select(settings.camera,error))return false;
            appliedCamera=settings.camera;
        }
        // Steering's existing adapter takes the raw PlayerSettings+12 pair:
        // 0 enables stability control, 1 disables it (DrawPair 51C7D0).
        player.SetPlayerSettings(launch.event.type==2 || settings.manualTransmission,!settings.stabilityControl);
        sirens.SetVolumes(settings.audioGains);
        if(helicopterAudio)helicopterAudio->SetVolumes(settings.audioGains);
        engineAudio.SetVolume(settings.audioGains[0]*settings.audioGains[5]*settings.audioGains[6]);
        engineAudio.SetNitrousVolume(settings.audioGains[0]*settings.audioGains[4]);
        engineAudio.SetPlayerSoundSettings(settings.audioGains,settings.audioModes[2]);
        countdownAudio.SetVolume(settings.audioGains[0]);
        momentAudio.SetVolumes(settings.audioGains);
        if(startupScene)startupScene->SetVolume(settings.audioGains[0]);
        return true;
    }

    void ChooseOpponentNames(unsigned count) {
        const auto& attributes=route.Attributes();
        const auto* event=attributes.image.Find(0x5cea9d46u,launch.event.collectionKey);
        const bool career=launch.mode==NativeDriveMode::CareerRace;
        const auto lookup=[&](const char* token) {
            return text->Lookup(NativePackageRegistry::NameHash(token));
        };
        // AddRacer 601F90: boss and character names precede the random language pool.
        for(unsigned i=0;i<count;++i) {
            char token[48];
            const char* name=nullptr;
            if(career && event && attributes.Flag(*event,0xff5ee5d6u)) {
                std::snprintf(token,sizeof(token),"BLACKLIST_RIVAL_%02d_LEADERBOARD",launch.event.group);
                name=lookup(token);
            } else if(career) {
                const auto* character=attributes.image.Find(0x5cea9d46u,route.OpponentCharacter(i,false));
                const auto key=character?attributes.Text(*character,0xbeab64c5u):std::string{};
                if(!key.empty()) name=lookup(key.c_str());
            }
            if(!name && text->LookupExact(NativePackageRegistry::NameHash("RACERNAME_000"))) {
                // Retry occupied names as in 5DC800. Bound retries for incomplete language data.
                for(unsigned attempt=0;attempt<600 && !name;++attempt) {
                    std::snprintf(token,sizeof(token),"RACERNAME_%03u",math::RandomBelow(150));
                    const auto* candidate=text->LookupExact(NativePackageRegistry::NameHash(token));
                    if(candidate && *candidate && playerName!=candidate &&
                       std::find(opponentNames.begin(),opponentNames.end(),candidate)==opponentNames.end())
                        name=candidate;
                }
            }
            opponentNames.emplace_back(name?name:"UNKNOWN");
        }
    }

    std::vector<RaceHudEntrant> Entrants() {
        struct Row {float distance,time;bool finished;RaceHudEntrant entrant;};
        std::vector<Row> rows;
        const auto add=[&](const std::string& name,float distance,float time,bool finished,bool player,unsigned opponentIndex) {
            RaceHudEntrant entrant;
            std::vector<unsigned short> wide(name.size()+1);
            text->Widen(name.c_str(),wide);
            entrant.name.assign(wide.begin(),std::find(wide.begin(),wide.end(),0));
            entrant.player=player;entrant.opponentIndex=opponentIndex;
            entrant.knockedOut=knockout && knockout->Eliminated(player?0:opponentIndex+1);
            entrant.busted=player && RaceBusted();
            entrant.progressPercent=route.Length()>0?100.f*(distance/route.Length()):0.f;
            if(speedtrap)entrant.speedtrapScore=speedtrap->Score(player?0:opponentIndex+1);
            rows.push_back({distance,time,finished,std::move(entrant)});
        };
        add(playerName.empty()?launch.ride.modelName:playerName,progress.distance,elapsed,
            knockout?knockout->Finished(0):progress.finished,true,0);
        for(unsigned i=0;i<opponents.Count();++i)
            add(opponentNames.at(i),opponents.Progress(i).distance,finishTimes[i],
                knockout?knockout->Finished(i+1):opponents.Progress(i).finished,false,i);
        const auto speedOrder=speedtrap?speedtrap->Order():std::vector<unsigned>{};
        std::stable_sort(rows.begin(),rows.end(),[&](const Row& a,const Row& b){
            if(speedtrap){
                const unsigned first=a.entrant.player?0:a.entrant.opponentIndex+1;
                const unsigned second=b.entrant.player?0:b.entrant.opponentIndex+1;
                return std::find(speedOrder.begin(),speedOrder.end(),first)<std::find(speedOrder.begin(),speedOrder.end(),second);
            }
            if(knockout)return knockout->Position(a.entrant.player?0:a.entrant.opponentIndex+1)<
                knockout->Position(b.entrant.player?0:b.entrant.opponentIndex+1);
            if(a.finished!=b.finished)return a.finished;
            if(a.finished)return a.time<b.time;
            return a.distance>b.distance;
        });
        std::vector<RaceHudEntrant> result;
        for(auto& row:rows){row.entrant.position=result.size()+1;result.push_back(std::move(row.entrant));}
        return result;
    }

};
NativeRaceSession::NativeRaceSession()=default;
NativeRaceSession::~NativeRaceSession()=default;
bool PrepareCareerLaunch(const std::filesystem::path& root,std::span<const std::uint8_t> profile,
        const NativePlayerCarCatalog& cars,const NativeQuickRaceCatalog& races,
        NativeDriveMode mode,NativeRaceLaunch& out,std::string& error,std::uint32_t eventHash,bool safehouseExit) {
    if(mode==NativeDriveMode::QuickRace) {error="career launch requires a career driving mode";return false;}
    if(profile.size()<0x401b) {error="career requires a loaded profile";return false;}
    const auto word=[&](std::size_t p) {
        return std::uint32_t(profile[p]) | std::uint32_t(profile[p+1])<<8 |
            std::uint32_t(profile[p+2])<<16 | std::uint32_t(profile[p+3])<<24;
    };
    // CareerSettings::SelectedCarKey, serialized by WriteFixedFields. The
    // selected ride may be a preset or a career record; LookupRecord does
    // not apply the Quick Race/category mask to this saved key.
    const auto key=word(0x4010);
    const auto* ride=cars.FindRecord(key);
    if(!ride) {error="saved career car is absent from the player garage";return false;}
    NativeRaceLaunch launch;launch.mode=mode;launch.ride=*ride;launch.playerCarKey=ride->physicsKey;
    launch.careerBin=profile[0x4014];
    launch.adaptiveDifficulty=DecodeNativeCareerRating(unsigned(profile[0x4019])|unsigned(profile[0x401a])<<8);
    if(mode==NativeDriveMode::FreeRoam) {
        if(!ReadCareerSpawn(root,profile,launch.spawn.emplace(),error,safehouseExit))return false;
    } else {
        const unsigned tier=profile[0x4014];
        if(tier<1 || tier>15) {error="career race requires an active blacklist bin";return false;}
        std::vector<NativeRaceScore> scores;
        if(!NativeQuickRaceCatalog::ReadProfileScores(profile,scores,error))return false;
        const auto available=races.SelectCareer(tier,scores);
        const auto selected=std::find_if(available.begin(),available.end(),
            [&](const auto& event){return event.eventHash==eventHash;});
        if(selected==available.end()) {error="select an available career sprint, circuit, drag, lap knockout, tollbooth or speedtrap";return false;}
        launch.event=*selected;launch.event.locked=false;launch.laps=selected->laps;
        NativeRaceRoute route;
        if(!route.LoadGeometry(root,*selected,error))return false;
        launch.opponents=unsigned(route.Opponents().size());
        // GRaceParameters_GetCatchUp5FC7A0 reads the selected event's byte,
        // including inherited values, rather than a custom-race default.
        const auto& attributes=route.Attributes();
        const auto* event=attributes.image.Find(0x5cea9d46u,selected->collectionKey);
        launch.catchUp=attributes.Flag(*event,0x10db04e6u);
        launch.optionsInitialized=true;
    }
    out=std::move(launch);error.clear();return true;
}
bool NativeRaceSession::Start(Window& window,const std::filesystem::path& root,const NativeRaceLaunch& launch,
                  const NativePlayerCarCatalog& cars, NativePackageRegistry& packages,NativeTextResources& text,
                  render::TextureArchive& textures,std::string& error,const std::function<bool()>& loadingFrame,
                  std::string playerName,audio::NativePoliceDispatch* speech) {
    const auto presentLoading=[&] {return !loadingFrame || loadingFrame();};
    auto next=std::make_unique<State>();
    auto& s=*next;
    s.police.SetPursuitCameraRequest(&s,[](void* context){static_cast<State*>(context)->RequestPursuitCamera();});
    s.playerName=std::move(playerName);s.dispatchSpeech=speech;
    s.root=root;s.launch=launch;s.packages=&packages;s.text=&text;s.textures=&textures;s.catalog=&cars;
    // Retain the sun's resident resources for the whole session, before NIS.
    if(!s.sunFlare.Prepare(window,root,textures,error))return false;
    car::DrivingPose spawn;
    float initialPlayerSpeed=launch.initialPlayerSpeed;
    if(s.PursuitChallenge()||s.FinalPursuit()){
        if(!s.route.LoadGeometry(root,launch.event,error))return false;
        if(s.FinalPursuit()){
            s.finalPursuit=std::make_unique<NativeCareerFinalPursuit>();
            if(!s.finalPursuit->Load(s.route,launch.event,error))return false;
            s.finalCallLanguage=SelectInstalledLanguage().key;
        }else{
            s.pursuitChallenge=std::make_unique<NativePursuitChallenge>();
            if(!s.pursuitChallenge->Load(s.route,launch.event,error))return false;
        }
    }
    if(s.OpenWorld()) {
        if(!launch.spawn) {error="free roam requires its authored world placement";return false;}
        spawn=*launch.spawn;
        // Challenge Series retains its authored race traffic percentage.
        float density=1;unsigned pattern=0;
        if(s.PursuitChallenge()||s.FinalPursuit()){
            const auto& a=s.route.Attributes();const auto* c=a.image.Find(0x5cea9d46u,launch.event.collectionKey);
            const int percent=std::bit_cast<int>(a.Number(*c,0xc64bc341u));
            density=std::clamp(percent,0,100)*.01f;
            const auto traffic=a.Text(*c,0x6319b692u);pattern=traffic.empty()?0:nfs::HashStringLower(traffic.c_str());
        }
        s.trafficEnabled=density>0;
        if(!s.traffic.Initialize(root,density,error,pattern))return false;
        if(s.FinalPursuit()){
            auto ride=launch.ride;ride.hasCareerHeat=true;ride.heat=s.finalPursuit->Heat();
            if(!s.police.Initialize(root,ride,error,launch.careerBin,s.finalPursuit->MaximumHeat()))return false;
            s.police.SetEpicPursuit(true);
        }else if(s.PursuitChallenge()){
            auto ride=launch.ride;ride.hasCareerHeat=true;ride.heat=s.pursuitChallenge->Heat();
            if(!s.police.Initialize(root,ride,error,14,s.pursuitChallenge->MaximumHeat()))return false;
        }else if(launch.careerBin==16){
            s.safehouseDrive=std::make_unique<NativeCareerSafehouseDrive>();
            if(!s.safehouseDrive->Load(root,error))return false;
            // initial_stateenter: SetCopsEnabled(false), before driving.
            s.launch.cops=false;
        } else {
            if(!s.police.Initialize(root,launch.ride,error,launch.careerBin))return false;
            if(launch.engagePursuit)s.police.RequestPursuit();
        }
    } else {
        if(!s.roads.LoadFromRoot(root,error) || !s.route.Load(root,launch.event,s.roads,error)) return false;
        if(launch.laps && !s.route.SetLaps(launch.laps,error)) return false;
        const unsigned opponentCount=launch.event.type==4?0:launch.opponents;
        // AddRacer601F90 consumes random names before SelectVehicles61D8E0.
        s.ChooseOpponentNames(opponentCount);
        if(!s.opponents.Initialize(root,launch.event,s.route,opponentCount,cars,error,launch.difficulty,
            launch.catchUp,launch.adaptiveDifficulty,launch.mode==NativeDriveMode::CareerRace,&launch.ride,
            launch.playerPerformanceOverride?std::span<const float>(*launch.playerPerformanceOverride):std::span<const float>{})) return false;
        if(launch.event.type==3){
            s.knockout=std::make_unique<NativeLapKnockout>();
            if(!s.knockout->Load(s.route,launch.event,s.opponents.Count()+1,error))return false;
        }
        if(launch.event.type==4){
            s.tollbooth=std::make_unique<NativeTollbooth>();
            if(!s.tollbooth->Load(root,s.route,launch.event,error))return false;
        }
        if(launch.event.type==5){
            s.speedtrap=std::make_unique<NativeSpeedtrap>();
            if(!s.speedtrap->Load(s.route,launch.event,s.opponents.Count()+1,error))return false;
        }
        spawn=s.opponents.PlayerSpawn();
        if(launch.mode==NativeDriveMode::CareerRace && launch.event.group==16) {
            if(!ReadNativeCareerIntroSettings(root,launch.event,s.intro,error)) return false;
            initialPlayerSpeed=s.intro.initialPlayerSpeed;
            s.elapsed=s.intro.startTime;
            if(s.intro.noPostRaceScreen&&!s.intro.postRaceActivity){
                s.scriptedExit=std::make_unique<NativeCareerScriptedExit>();
                if(!s.scriptedExit->Load(root,launch.event,error,&s.route))return false;
            }
        }
        // ScriptRaceStartup settles the traffic percentage before 41EC20 reads it.
        const auto& attributes=s.route.Attributes();
        const auto* event=attributes.image.Find(0x5cea9d46u,launch.event.collectionKey);
        if(event){
            s.dispatchPursuitRace=attributes.Flag(*event,0x2b1f54f6u);
            s.dispatchDDay=attributes.Flag(*event,0x8cb01abfu);
            if(!(launch.mode==NativeDriveMode::CareerRace && launch.event.group==16)){
                // basicrace.initial passes CopsInRace to SetCopsEnabled.
                // A custom Quick Race owns its selected option.
                s.racePatrols=launch.mode==NativeDriveMode::QuickRace?launch.cops:
                    attributes.Flag(*event,0x3918e889u);
                if(s.racePatrols) {
                    float maximum=std::bit_cast<float>(attributes.Number(*event,0xf5a03629u));
                    if(!(maximum>=1))maximum=5;
                    if(!s.police.Initialize(root,launch.ride,error,launch.careerBin,maximum,
                            !attributes.Flag(*event,0x2b1f54f6u)))return false;
                }
                s.intro.rollingStart=attributes.Flag(*event,0xb809d19cu);
                s.intro.initialPlayerSpeed=std::bit_cast<float>(attributes.Number(*event,0x3a0e4b19u));
                if(!std::isfinite(s.intro.initialPlayerSpeed)||s.intro.initialPlayerSpeed<0){
                    error="invalid authored race start speed";return false;
                }
                if(s.intro.rollingStart)initialPlayerSpeed=s.intro.initialPlayerSpeed;
            }
        }
        if(event && launch.event.type!=2) {
            constexpr int quickPercent[]{0,10,30,50};
            int percent=launch.mode==NativeDriveMode::QuickRace
                ? quickPercent[std::min(launch.traffic,3u)]
                : std::bit_cast<int>(attributes.Number(*event,0xc64bc341u));
            const int overridePercent=std::bit_cast<int>(attributes.Number(*event,0x5e161bbau));
            if(overridePercent>0) percent=overridePercent;
            if(percent>0) {
                const auto name=attributes.Text(*event,0x6319b692u);
                const unsigned pattern=name.empty()?0:nfs::HashStringLower(name.c_str());
                if(!s.traffic.Initialize(root,std::min(percent,100)*.01f,error,pattern)) return false;
                s.trafficEnabled=true;
            }
        }
    }
    if(!s.FreeRoam()) {
        const auto& attributes=s.route.Attributes();
        if(const auto* event=attributes.image.Find(0x5cea9d46u,launch.event.collectionKey)) {
            s.startupNis=attributes.Text(*event,0xdec18d3eu);
            // SetCurrentTimeOfDay605780 retains the current sky for a negative phase.
            if(!s.PursuitChallenge()) {
                const auto time=attributes.Value(*event,0x9dff3c3du);
                if(attributes.image.Range(time,4)) {
                    const float phase=std::bit_cast<float>(attributes.image.Word(time));
                    if(phase>=0)s.authoredSkyPhase=phase;
                }
            }
            // basicrace.prerace also calls SetChanceOfRain6054A0 for pursuit events.
            const auto chance=attributes.Value(*event,0x547486aeu);
            if(attributes.image.Range(chance,4))
                s.authoredRainChance=std::bit_cast<float>(attributes.image.Word(chance));
        }
    }
    if(!presentLoading() || !s.world.Load(window,root,spawn.transform.data()+12,error,loadingFrame,!s.FreeRoam()) || !presentLoading())return false;
    if(s.authoredSkyPhase) {
        auto phase=s.world.SkyPhase();phase.phase=*s.authoredSkyPhase;s.world.SetSkyPhase(phase);
    }
    if(s.authoredRainChance)s.world.SetRainChance(*s.authoredRainChance);
    s.world.SetSharedTextures(*s.textures);
    if((s.FreeRoam()||s.CanAbandonToFreeRoam())&&!s.safehouseDrive&&
       !s.safehouseZones.Load(root,error))return false;
    std::vector<render::NativeSceneryGroupRequest> barriers;
    for(const auto& barrier:s.route.Barriers())barriers.push_back({barrier.name,barrier.hasPrefix});
    // basicrace.prerace_stateenter_12 closes the door before its first tick.
    if(s.finalPursuit)barriers.push_back({std::string(s.finalPursuit->DoorGroup()),false});
    if(!s.world.SetSceneryGroups(barriers,error) ||
       !s.player.Initialize(root,launch.playerCarKey,spawn,error,launch.ride.modelName,
           launch.ride.hasUpgradePackage ? std::span<const unsigned>(launch.ride.upgrades) : std::span<const unsigned>{},
           false,car::DrivingSuspension::Racer,launch.playerUpgradeShares) ||
       !s.engineAudio.Load(root,launch.playerCarKey,error,&s.player.Attributes()) ||
       !s.sirens.Load(root,error) ||
       !s.momentAudio.Initialize(root,error) ||
       !s.cameraAudio.Load(root,error) ||
       !LoadCar(s.playerRenderer,window,root,launch.ride,s.world,*s.textures,error)) return false;
    if(!presentLoading())return false;
    if(s.dispatchSpeech&&!s.dispatchSpeech->EnterDriving(root,error))return false;
    if(s.PoliceActive()) {
        s.helicopterAudio=std::make_shared<audio::NativeHelicopterAudio>();
        if(!s.helicopterAudio->Load(root,error)||
           !s.helicopterRenderer.Load(window,root,s.world.VehicleLighting(s.textures),error)||!presentLoading())return false;
        s.helicopterAudio->SetVolumes(s.screens.Settings().audioGains);
        s.engineAudio.AttachHelicopterPlayback(s.helicopterAudio);
        std::vector<NativePlayerCarRide> roster;
        if(!s.police.GroundRoster(roster,error))return false;
        for(const auto& ride:roster)
            if(!s.PreparePopulationCar(window,ride,error) || !presentLoading())return false;
    }
    if(!s.engineAudio.AttachSirenPlayback(s.sirens.Playback(),error))return false;
    const car::DrivingWorld drivingWorld{s.world.Scene(),s.world.Collision()};
    if(!s.player.PlaceOnGround(drivingWorld,error) || (!s.OpenWorld() && !s.opponents.PlaceOnGround(drivingWorld,error))) return false;
    // PVehicle670210 takes its forward axis from the ground-fitted body.
    if(initialPlayerSpeed>0)s.player.SetSpeed(initialPlayerSpeed);
    if(launch.event.type==2 && !s.OpenWorld()){
        s.player.EnableDragster(true,true);
        s.drag=std::make_unique<ai::NativeDragDriver>();
        if(!s.drag->Initialize(s.route,s.player,error))return false;
        s.playerGrid={s.player.State().body,s.player.State().velocity};
        s.opponents.SaveStartPositions();
    }
    if(s.pursuitChallenge&&!s.police.StartAuthoredPursuit(drivingWorld,s.pursuitChallenge->Cops(),s.player,error))return false;
    if(s.finalPursuit&&!s.police.BeginAuthoredPursuit(s.finalPursuit->Cops(),error))return false;
    const car::DrivingPose initial{s.player.State().body,s.player.State().velocity};
    if(s.OpenWorld()){
        if(!s.recovery.InitializeFreeRoam(initial,error))return false;
    }else if(!s.recovery.Initialize(s.route,initial,error))return false;
    if(!s.RefreshTraffic(window,error))return false;
    // The first field refresh still sees the default AI population. Warm the
    // spawn zone afterwards so that refresh cannot evict its models before GO.
    if(s.trafficEnabled) {
        std::vector<NativePlayerCarRide> roster;
        if(!s.traffic.InitialRoster(spawn.transform.data()+12,roster,error))return false;
        for(const auto& ride:roster)
            if(!s.PreparePopulationCar(window,ride,error) || !presentLoading())return false;
    }
    for(unsigned i=0;i<s.opponents.Count();++i) {
        auto renderer=std::make_unique<car::NativeRaceCarRenderer>();
        if(!LoadCar(*renderer,window,root,s.opponents.Ride(i),s.world,*s.textures,error)) return false;
        s.opponentRenderers.push_back(std::move(renderer));
        if(!presentLoading())return false;
    }
    if(!s.camera.Load(root,launch.playerCarKey,s.screens.Settings().camera,error) ||
       !s.screens.BindPackages(packages,text,error)) return false;
    unsigned cameraModes=0;
    for(unsigned mode=0;mode<7;++mode)if(s.camera.Available(mode))cameraModes|=1u<<mode;
    s.screens.SetCameraModes(cameraModes);
    if(launch.engagePursuit)s.camera.StartDrivePulse();
    s.camera.SetSpeedRange(s.player.Parameters().maxSpeed);
    s.appliedCamera=s.screens.Settings().camera;
    if(!s.ApplySettings(error))return false;
    const auto* gaugeRide=launch.hudCarRecordKey?cars.FindRecord(*launch.hudCarRecordKey):nullptr;
    if(launch.hudCarRecordKey&&!gaugeRide){error="frontend gauge car is absent from the player garage";return false;}
    frontend::native::NativeGaugeLayout gauge;
    const auto& gaugeAttributes=s.route.Attributes();
    const auto* gaugeEvent=gaugeAttributes.image.Find(0x5cea9d46u,launch.event.collectionKey);
    s.observeOpponentWinner=s.launch.mode==NativeDriveMode::CareerRace && s.launch.event.type<=2 &&
        gaugeEvent && !gaugeAttributes.Flag(*gaugeEvent,0x40f9929fu);
    s.pursuitRace=gaugeEvent && gaugeAttributes.Flag(*gaugeEvent,0x2b1f54f6u);
    // GInfractionManager::Report 5FDDA0 admits roaming and pursuit race parameters.
    s.police.SetInfractionReporting(s.FreeRoam() || s.pursuitRace);
    const bool customize=!s.drag && (s.FreeRoam() || (gaugeEvent && !s.pursuitRace));
    const auto* customization=customize && gaugeRide?&gaugeRide->hudParts:nullptr;
    if(!frontend::native::ReadNativeGaugeLayout(root,gaugeRide?*gaugeRide:launch.ride,customization,gauge,error))return false;
    s.hudGauge=gauge;
    s.screens.SetGaugeColours(gauge.colours);
    s.screens.BeginRace(s.FreeRoam(),launch.mode==NativeDriveMode::CareerRace || s.FreeRoam(),bool(s.drag));
    s.screens.SetCanAbandonToFreeRoam(s.CanAbandonToFreeRoam());
    if(s.pursuitChallenge){
        const RaceHudMilestone goal{frontend::MilestoneIconHash(s.pursuitChallenge->Name(),1),false};
        s.screens.BindCareerMilestones(std::span(&goal,1));
    }

    if(!presentLoading())return false;
    s.finishTimes.assign(s.opponents.Count(),0);
    s.opponentStatistics.resize(s.opponents.Count());
    s.resultVehicles.push_back(&s.player);s.opponents.AppendVehicles(s.resultVehicles);
    // A Drag without a startup scene enters the same prerace owner directly.
    if(s.drag&&s.startupNis.empty())
        for(auto* vehicle:s.resultVehicles)if(vehicle)vehicle->SetStaging(true);
    if(s.OpenWorld() || s.intro.rollingStart) s.started=true;
    else {
        if(!s.countdown.BindPackage(*s.screens.HudPackage(),error)) return false;
        s.countdown.Start();s.engineAudio.ChannelFlag(true,8);
    }
    sim::SimulationRandom::Shared().Reset();
    s.simulationRate=platform::SelectedSimulationRate();
    s.scheduler.step=1.f/static_cast<float>(s.simulationRate);
    LogInfo("Driving simulation frequency: %u Hz",s.simulationRate);
    if(!s.OpenWorld() && !s.progress.Update(s.route,spawn.transform.data()+12,error)) return false;
    if(!s.FreeRoam()&&!s.startupNis.empty()){
        std::vector<nis::NativeActivityCarBinding> actors;
        actors.push_back({"ZPM_Car1",&s.player,&s.playerRenderer});
        for(unsigned i=0;i<s.opponents.Count();++i)
            actors.push_back({"ZPM_Car"+std::to_string(i+2),s.field[i+1],s.opponentRenderers[i].get()});
        s.startupScene=std::make_unique<nis::NativeActivitySceneRenderer>();
        // The accepted Drag startup passes its authored race-start trigger to
        // EPlayRaceNIS. Keep that event input independent of PlaceOnGround.
        const auto* startupMarker=s.drag?&s.route.Points().front():nullptr;
        if(!s.startupScene->LoadStartup(root,s.startupNis,actors,s.world,error,startupMarker))return false;
        if(!s.OpenWorld()&&!s.intro.rollingStart)s.gridStartup.WaitForNis();
        // IntroNisToll01: the real scene start selects FadeScreenOn(0).
        if(!s.SelectWorldFade(0x5079c8f8u,error))return false;
        s.startupScene->SetVolume(s.screens.Settings().audioGains[0]);
        if(!s.intro.rollingStart&&!s.countdownAudio.Load(root,s.startupNis,
                s.startupScene->CameraTrackChoice(),error))return false;
        LogInfo("Native startup NIS selected: scene=%s track=%u actors=%zu",s.startupNis.c_str(),
            s.startupScene->CameraTrackChoice(),actors.size());
    }
    if(!presentLoading())return false;
    if(s.finalPursuit){
        s.finalStart=std::make_unique<NativeFinalPursuitStart>();
        if(!s.finalStart->Load(root,s.finalPursuit->StartCameraGroup(),s.finalPursuit->StartCameraName(),
                s.police.RoadNetwork(),*s.world.Scene(),s.player,s.trace,error))return false;
    }
    LogInfo("Native driving started: mode=%u car=%s opponents=%u laps=%u spawn=%.3f,%.3f,%.3f",
            unsigned(launch.mode),launch.ride.modelName.c_str(),s.opponents.Count(),s.route.Laps(),
            s.player.State().body[12],s.player.State().body[13],s.player.State().body[14]);
    if((s.OpenWorld()||s.drag||s.intro.rollingStart||s.startupNis.empty())&&!s.BeginHudResources(error))return false;
    state_=std::move(next);
    // GameLoadCompletion::ResetLoadClock627860 precedes loading dismissal.
    state_->scheduler.ResetClock(std::bit_cast<unsigned>(copy::publishedWallClockTicks));
    return true;
}
render::NativeSkyPhase NativeRaceSession::SkyPhase() const {return state_?state_->world.SkyPhase():render::NativeSkyPhase{};}
void NativeRaceSession::SetSkyPhase(render::NativeSkyPhase value) {
    if(!state_)return;
    // The persistent FE sky supplies direction of travel; an authored race
    // phase has already been selected by ApplyTime5FD210 before world entry.
    if(state_->authoredSkyPhase)value.phase=*state_->authoredSkyPhase;
    state_->world.SetSkyPhase(value);
}
bool NativeRaceSession::ApplyProfileOptions(std::span<const std::uint8_t> profile,unsigned player,std::string& error,bool defaultMetric) {
    if(!state_){error="race session has not started";return false;}
    if(!state_->screens.ReadProfileOptions(profile,player,error,defaultMetric))return false;
    const auto& attributes=state_->route.Attributes();
    const auto* event=attributes.image.Find(0x5cea9d46u,state_->launch.event.collectionKey);
    const bool primary=!profile.empty() && (state_->launch.mode==NativeDriveMode::QuickRace ||
        (event&&attributes.Flag(*event,0x1c650104u)));
    state_->screens.SetPauseRaceContext(state_->launch.event.type,primary);
    if(!frontend::native::ReadNativePerformanceSettings(state_->root,profile,state_->launch.ride,state_->performanceTuning,error))return false;
    state_->performanceTuningLoaded=true;
    // ScriptIntroMovies::SelectTutorial_6124E0 consumes career flag0x100
    // only for a first Tollbooth tutorial, after loading/the intro NIS.
    state_->tollboothTutorialPending=state_->launch.event.type==4 &&
        profile.size()>0x401c && !(profile[0x401c]&1u);
    if(state_->launch.manualTransmission){
        auto settings=state_->screens.Settings();
        settings.manualTransmission=*state_->launch.manualTransmission;
        state_->screens.SetSettings(settings);
    }
    // Resolve bin vaults and profile records once, outside the driving loop.
    if(!state_->milestonesLoaded && state_->FreeRoam() && !profile.empty()) {
        std::vector<NativeCareerMilestone> records;
        if(!ReadNativeCareerMilestones(state_->root,profile,state_->launch.careerBin,records,error))return false;
        std::array<RaceHudMilestone,4> rows{};unsigned count=0;
        for(const auto& record:records)if(!record.speedTrap && count<rows.size()) {
            rows[count++]={frontend::MilestoneIconHash(record.nameHash,1),record.phase==3 || record.phase==4};
        }
        state_->screens.BindCareerMilestones(std::span<const RaceHudMilestone>(rows.data(),count));
        if(!LoadNativeCareerSpeedCameras(state_->root,profile,state_->speedCameras,error))return false;
        state_->milestonesLoaded=true;
    }

    state_->optionsPlayer=player;
    if(!profile.empty()) {
        constexpr unsigned stored=0x10+0x59f9+4+0x20+0xf0;
        std::uint32_t mapCategories;
        std::memcpy(&mapCategories,profile.data()+stored+0x40-0x24,sizeof mapCategories);
        state_->showSafehouseOnMap=(mapCategories&0x00200000u)!=0;
        state_->mapCategories=mapCategories;
        state_->screens.SetMinimapFacilityMask(mapCategories);
    }
    return state_->ApplySettings(error);
}
bool NativeRaceSession::TakeTollboothTutorialRequest(){
    return state_&&!state_->startupScene&&std::exchange(state_->tollboothTutorialPending,false);
}
bool NativeRaceSession::PumpSpeedCameraSave(std::span<const std::uint8_t> profile,
        std::vector<std::uint8_t>& updated,std::string& error) {
    if(!state_||!state_->speedCameraSaveRequested)return true;
    auto& s=*state_;
    if(!ApplyNativeSpeedCameraResult(s.root,profile,s.launch.ride.recordKey,*s.photographedCamera,
            s.photographedSpeed,updated,error))return false;
    s.speedCameraSaveRequested=false;s.photographedCamera.reset();return true;
}
bool NativeRaceSession::PublishOpponentFinishRating(std::vector<std::uint8_t>& profile,std::string& error) {
    if(!state_ || !state_->opponentFinishRating)return true;
    if(!PublishNativeOpponentFinishRating(profile,*state_->opponentFinishRating,
            state_->launch.adaptiveDifficulty,error))return false;
    if(state_->completion)state_->completion->initialRating=state_->launch.adaptiveDifficulty;
    state_->opponentFinishRating.reset();
    return true;
}
std::span<const std::uint8_t> NativeRaceSession::ControlProfile()const{return state_?state_->screens.ControlProfile():std::span<const std::uint8_t>{};}
frontend::native::NativeMenuControls* NativeRaceSession::Controls(){return state_?state_->screens.Controls():nullptr;}
bool NativeRaceSession::PublishChangedOptions(std::span<std::uint8_t> profile,std::string& error,bool* bindingsChanged) {
    if(bindingsChanged)*bindingsChanged=false;
    if(!state_ || (!state_->optionsChanged&&!state_->screens.BindingsReloadPending()))return true;
    if(!state_->screens.WriteProfileOptions(profile,state_->optionsPlayer,error))return false;
    state_->optionsChanged=false;
    const bool reload=state_->screens.TakeBindingsReload();
    if(bindingsChanged)*bindingsChanged=reload;
    return true;
}
void NativeRaceSession::Input(MainMenuEvent event) {
    if(state_&&state_->startupScene){
        // FEngHud HUDACTION_SKIPNIS/action50 uses FE_ACTION_ACCEPT's
        // fresh press (trigger kind1), delivered by the ordinary window input.
        if(event.message==0x0c407210u)state_->startupScene->SkipStartup();
        return;
    }
    if(state_&&state_->arrestScene)return;
    if(state_ && (state_->screens.Paused() || state_->screens.ResultsActive())) state_->screens.Input(event);
}
void NativeRaceSession::Pointer(int x,int y,bool accept) {
    if(!state_||state_->startupScene||state_->arrestScene) return;
    const auto guid=state_->overlay.HitTest(x,y,[this](std::uint32_t hit) {
        return state_->screens.ButtonGuid(hit)!=0;
    });
    if(guid) Input({accept?0x0c407210u:0xc98356bau,guid});
}
bool NativeRaceSession::PumpCareerSms(std::span<const std::uint8_t> profile,std::vector<std::uint8_t>& updated,std::string& error) {
    updated.clear();if(!state_)return true;auto& s=*state_;
    if(!s.finalCalls.empty()&&!s.finalCallActive&&!s.screens.Sms().Active()){
        const auto id=s.finalCalls.front();
        const auto language=s.finalCallLanguage;
        const bool textCall=language==5||language==7||language==13||language==12||language==6;
        if(textCall){
            if(!s.screens.Sms().OpenExistingMessage(profile,id,*s.packages,*s.text,*s.textures,updated,error))return false;
            s.screens.StartSmsBackground();
        }else{
            audio::NativeNisStreamSelection selection;
            if(!audio::ReadNativeCellCallSelection(s.root,id,selection,error)||
               !s.finalCallAudio.LoadSelection(selection,error))return false;
            s.finalCallAudio.SetVolume(s.screens.Settings().audioGains[0]*s.screens.Settings().audioGains[1]);
            if(!s.finalCallAudio.Start(error))return false;
            s.finalCallActive=true;
        }
        s.finalCalls.erase(s.finalCalls.begin());
        return true;
    }
    // CanPlaySMS5EC040: a running player in free roam, no race activity,
    // cinema/vehicle animation, modal/fade, loading or pursuit owner431D70.
    // The native frame is entered only after all synchronous loading ends.
    const bool allowed=s.FreeRoam()&&s.started&&!s.safehouseDrive&&!s.startupScene&&!s.arrestScene&&
        !s.scriptedExit&&!s.pursuitMoment.Active()&&!s.returning&&!s.screens.Paused()&&
        !s.screens.ResultsActive()&&!s.police.PursuitActive()&&!s.player.PlayerAIControlled();
    const bool active=s.screens.Sms().Active();
    if(!s.screens.Sms().Pump(profile,allowed,*s.packages,*s.text,*s.textures,updated,error))return false;
    if(!active&&s.screens.Sms().Active())s.screens.StartSmsBackground();
    return true;
}
bool NativeRaceSession::ReturnRequested() const {
    return state_&&state_->returning&&!state_->screens.PursuitRewardsActive();
}
bool NativeRaceSession::NoPostRaceScreen() const {return state_ && state_->intro.noPostRaceScreen;}
std::optional<float> NativeRaceSession::LicensedMusicGain() const {
    if(!state_||state_->startupScene||state_->screens.ResultsActive()||
       state_->screens.PursuitRewardsActive()||state_->scriptedExit||
       (state_->launch.mode==NativeDriveMode::CareerRace&&state_->launch.event.group==16))
        return std::nullopt;
    const auto phase=state_->police.Pursuit().phase;
    if(state_->screens.Settings().audioModes[0] && (phase==ai::NativePursuitPhase::Pursuit||
       phase==ai::NativePursuitPhase::Cooldown||phase==ai::NativePursuitPhase::Busted))return std::nullopt;
    const auto& gain=state_->screens.Settings().audioGains;
    return gain[0]*gain[3];
}
bool NativeRaceSession::PumpMusic(audio::NativeMenuMusic& music,
        std::span<const std::uint8_t> profile,std::string& error) {
    if(!state_)return music.Pump(false,error);
    auto& s=*state_;
    if(s.musicPathResetPending) {
        // RestartRace4C2170 retains manager1/PFData service. Its later
        // RestartRace4DF490 cancels the path, without another initial100.
        music.Stop();s.pursuitMusicStarted=false;s.musicPathResetPending=false;
    }
    struct TraceMusic {
        State& state;
        audio::NativeMenuMusic& music;
        ~TraceMusic() {
            auto& s=state;
            if(!s.worldTrace || !s.worldTraceSample || s.worldTraceMusicSample==s.worldTraceSample)return;
            s.worldTraceMusicSample=s.worldTraceSample;
            const auto v=music.PlaybackSnapshot();
            LogInfo("World music: session=%u id=%u frame=%u mono=%.6f phase=%u requestedControl=%d interactive=%u musicGain=%.6f playing=%u title=%u pursuit=%u ambience=%u preview=%u decoder=%u ended=%u started=%u rate=%u queuedFrames=%u arrangement=%u node=%d segment=%u decodedChannels=%u outputGain=%.6f submittedFrames=%llu unequalFrames=%llu nonzeroFrames=%llu",
                s.worldTraceSession,s.worldTraceSample,s.worldTraceFrame,WorldTraceMonotonicSeconds(),unsigned(s.police.Pursuit().phase),
                int(s.pursuitMusicControl),unsigned(s.screens.Settings().audioModes[0]!=0),
                s.screens.Settings().audioGains[0]*s.screens.Settings().audioGains[3],
                unsigned(v.playing),unsigned(v.title),unsigned(v.pursuit),unsigned(v.ambience),unsigned(v.preview),
                unsigned(v.decoderOpen),unsigned(v.trackEnded),unsigned(v.deviceStarted),v.sampleRate,v.queuedFrames,
                v.arrangement,v.node,v.segment,v.decodedChannels,v.gain,
                static_cast<unsigned long long>(v.submittedFrames),static_cast<unsigned long long>(v.unequalFrames),
                static_cast<unsigned long long>(v.nonzeroFrames));
        }
    } traceMusic{s,music};
    const auto phase=s.police.Pursuit().phase;
    const bool active=phase==ai::NativePursuitPhase::Pursuit || phase==ai::NativePursuitPhase::Cooldown;
    const auto& gains=s.screens.Settings().audioGains;
    const float gain=gains[0]*gains[3];
    // Start4E7500 tests interactive music (sound state +28) and playback
    // gain. AdvancePhase4E7570 retires it when either test stops passing.
    const bool interactive=s.screens.Settings().audioModes[0]!=0 && gain!=0.f;
    if(!interactive && s.pursuitMusicStarted) {
        music.Stop();s.pursuitMusicStarted=false;
    }
    if(active && interactive && !s.pursuitMusicStarted) {
        // Native Start4E7500 requests016E7282, whose MPF script picks a node
        // from named PursuitID. The resident music owner chooses arrangement.
        music.Stop();
        if(!music.PumpPursuit(s.pursuitMusicControl,gain,error))return false;
        s.pursuitMusicStarted=true;
    }
    if(s.pursuitMusicStarted) {
        if(phase!=s.musicPursuitPhase) {
            // EvadedOutcome411070 posts kind14. The SoundAI PerpBusted
            // receiver700F70 posts kind15 (registration720357).
            if(phase==ai::NativePursuitPhase::Evaded && !music.PursuitEvent(0x01e2814eu,error))return false;
            if(phase==ai::NativePursuitPhase::Busted && !music.PursuitEvent(0x014c6876u,error))return false;
            s.musicPursuitPhase=phase;
        }
        if(!music.PumpPursuit(s.pursuitMusicControl,gain,error))return false;
        // Signals are the real PFData callbacks, including InteractiveDone.
        // The terminal node and device drain decide when licensed music resumes.
        music.TakePursuitSignals();
        if(phase!=ai::NativePursuitPhase::Evaded || !music.PursuitFinished())return true;
        music.Stop();s.pursuitMusicStarted=false;
    }
    // CheckRestart4DF490 keeps the regional Pathfinder bank in Drag, DDay
    // and when the in-game EA Trax option is disabled. PickBank4DF6D0
    // captures the player's location, independently of the active camera.
    if(!s.startupScene && !s.screens.ResultsActive() && !s.scriptedExit &&
       (s.drag || (s.launch.event.catalogFlags&1u) || !s.screens.Settings().audioModes[1])) {
        return music.PumpAmbience(s.world.AmbienceBankAt(s.player.State().body.data()+12),gain,error);
    }
    if(const auto licensed=LicensedMusicGain())return music.PumpLicensed(true,profile,*licensed,error);
    return music.Pump(false,error);
}
bool NativeRaceSession::TakeChallengePartsAward() {
    return state_ && std::exchange(state_->challengePartsAward,false);
}
std::optional<NativeRaceCompletion> NativeRaceSession::TakeCompletion() {
    if(!state_)return {};
    return std::exchange(state_->completion,{});
}
bool NativeRaceSession::TakePursuitOutcome(ai::NativePursuitSnapshot& outcome) {
    if(!state_ || !state_->FreeRoam())return false;
    if(state_->police.Pursuit().phase==ai::NativePursuitPhase::Busted && !state_->arrestPresented)return false;
    return state_->police.TakeOutcome(outcome);
}
bool NativeRaceSession::TakeAbandonedRacePursuit(ai::NativePursuitSnapshot& outcome) {
    // The restricted career menu's MAbandon removes race ownership first.
    // Only that explicit choice transfers the retained bust to free-roam FE.
    if(!state_ || state_->launch.mode!=NativeDriveMode::CareerRace || !state_->abandonBustedRace ||
       !state_->RaceBusted() || !state_->arrestPresented)return false;
    state_->abandonBustedRace=false;
    return state_->police.TakeOutcome(outcome);
}
std::optional<NativeRaceLaunch> NativeRaceSession::TakeFreeRoamTransition() {
    if(!state_||!std::exchange(state_->freeRoamTransition,false))return {};
    return state_->launch;
}
bool NativeRaceSession::HasScriptedExit()const{return state_&&bool(state_->scriptedExit);}
bool NativeRaceSession::TakeFirstSafehouseArrival(std::uint32_t& respawnKey){
    return state_&&state_->safehouseDrive&&state_->safehouseDrive->TakeArrival(respawnKey);
}
const NativeRacePose* NativeRaceSession::FirstSafehouseTarget()const{
    return state_&&state_->safehouseDrive&&!state_->safehouseDrive->AtTarget()?&state_->safehouseDrive->Target():nullptr;
}
std::span<const NativeSafehouseZone> NativeRaceSession::OrdinarySafehouses() const {
    return state_?state_->safehouseZones.Zones():std::span<const NativeSafehouseZone>{};
}
bool NativeRaceSession::OrdinarySafehouseMarkersVisible() const {
    return state_&&state_->SafehouseEligible();
}
bool NativeRaceSession::TakeSafehouseArrival(unsigned& respawnKey) {
    if(!state_||!state_->safehouseArrival)return false;
    respawnKey=std::exchange(state_->safehouseArrival,0u);return true;
}
NativeCareerScriptedExitEvents NativeRaceSession::TakeScriptedExitEvents(){return HasScriptedExit()?state_->scriptedExit->TakeEvents():NativeCareerScriptedExitEvents{};}
bool NativeRaceSession::MarkScriptedExitProfile(std::span<const std::uint8_t>profile,std::vector<std::uint8_t>&output,std::string&error)const{
    if(!HasScriptedExit()){error="race session has no authored scripted exit";return false;}
    return state_->scriptedExit->MarkPostRaceProfile(profile,output,error);
}
void NativeRaceSession::ScriptedExitFlowReadyForOutro(){if(HasScriptedExit())state_->scriptedExit->FlowReadyForOutro();}
std::string NativeRaceSession::CareerIntroMovie() const {
    if(!state_ || state_->launch.mode!=NativeDriveMode::CareerRace)return {};
    const auto& attrs=state_->route.Attributes();
    const auto* activity=attrs.image.Find(0x5cea9d46u,state_->launch.event.collectionKey);
    return activity?attrs.Text(*activity,HashString("IntroMovie")):std::string{};
}
void NativeRaceSession::InGameMovieFinished(std::string_view movie){
    if(HasScriptedExit())state_->scriptedExit->MovieFinished(movie);
    // Finish_56B5C0 posts MovieFinished, pops InGameAnyMovie, then creates
    // FadeScreenOn(0). The startup or HUD owner releases the blackout.
    state_->movieFadePending=true;
}
bool NativeRaceSession::ShowPursuitRewards(const ai::NativePursuitSnapshot& result,
        std::span<const NativeCareerMilestone> awarded,std::span<const NativeCareerMilestone> milestones,
        std::string& error) {
    if (!state_) {
        error = "pursuit rewards require a resident driving session";
        return false;
    }
    return state_->screens.ShowPursuitRewards(*state_->packages,*state_->text,result,awarded,milestones,error);
}
void NativeRaceSession::SaveFailed() {
    if(!state_)return;
    state_->challengePartsNoticePending=false;
    state_->screens.SaveFailed();
}

bool NativeRaceSession::RenderActivityScene(Window& window,nis::NativeActivitySceneRenderer& scene,
                                           unsigned milliseconds,std::string& error) {
    if(!state_) {error="NIS presentation requires a resident race world";return false;}
    auto& s=*state_;
    ConsumeInactiveFrameClock();
    render::PublishNativeVisualTreatmentSubject(window.Device(),s.TreatmentSubject());
    return scene.Render(window,state_->world,*state_->textures,milliseconds,error);
}
void NativeRaceSession::ConsumeInactiveFrameClock() {
    if(!state_)return;
    float ignoredAnimation;
    state_->scheduler.OfflineFrameStepsAt(
        std::bit_cast<unsigned>(copy::publishedWallClockTicks),ignoredAnimation);
}
bool NativeRaceSession::Frame(Window& window,unsigned milliseconds,std::string& error) {
    return FrameWithOverlay(window,milliseconds,error,nullptr);
}
bool NativeRaceSession::State::SelectWorldFade(unsigned script,std::string& error) {
    constexpr unsigned black=0x5079c8f8u;
    if(!worldFade) {
        const auto* source=packages->Materialize("FadeScreen.fng",error);
        if(!source)return false;
        worldFade.emplace(*source);
        auto* surface=worldFade->FindHash(0x027ff2dcu);
        if(!surface||!surface->SelectScript(black)) {
            error="missing world fade surface";return false;
        }
        for(auto root:worldFade->Roots())if(worldFade->Objects()[root].guid!=surface->guid)
            worldFade->SetTreeVisible(worldFade->Objects()[root].hash,false);
    }
    auto* surface=worldFade->FindHash(0x027ff2dcu);
    if(surface->currentScriptHash!=script&&!surface->SelectScript(script)) {
        error="missing world fade script";return false;
    }
    // EFadeScreenOn62C9A0 and EFadeScreenOff621E80 publish these actual
    // channel events independently of the surface's subsequent opacity.
    if(script==0x5079c8f8u||script==0xd42290ddu) {
        engineAudio.ChannelFlag(true,14);engineAudio.ChannelFlag(true,11);
    } else if(script==0x014035fbu||script==0x0161a918u||script==0x01767f7eu||script==0x0016a259u) {
        engineAudio.ChannelFlag(false,14);engineAudio.ChannelFlag(false,11);
    }
    return true;
}
bool NativeRaceSession::State::RenderWorldFade(Window& window,unsigned milliseconds,std::string& error) {
    if(!worldFade)return true;
    // The global FE pass applies the Xbox FEScalingMode=1 safe area too.
    const bool xboxSafeArea=ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360;
    if(!globalLayer.Render(window,*worldFade,*textures,*text,nullptr,false,nullptr,xboxSafeArea))return false;
    worldFade->Advance(FrontendEvents::TimelineStep(float(milliseconds)/1000.f));
    if(worldFade->FindHash(0x027ff2dcu)->WordAt(12)==0)worldFade.reset();
    return true;
}
bool NativeRaceSession::DismissWorldFade(std::string& error) {
    // FEngHud58CA30 releases the loading blackout with the fast fade.
    return state_->SelectWorldFade(0x014035fbu,error);
}
bool NativeRaceSession::FrameWithOverlay(Window& window,unsigned milliseconds,std::string& error,
        const frontend::native::NativePackage* overlayPackage) {
    auto& s=*state_;
    if(!s.screens.CheckOptionsError(error))return false;
    s.screens.SetGamepadConnected(window.HasGamepad());
    const bool capture=PerfCaptureEnabled();
    if(capture)platform::perf::BeginFrame(++s.perfFrameStamp,static_cast<unsigned>(ConfiguredGraphicsProfile()),6);
    struct FrameEnd {
        bool enabled;
        ~FrameEnd(){if(enabled)platform::perf::EndFrame();}
    } frameEnd{capture};
    if(s.worldTrace) {
        ++s.worldTraceFrame;
        s.worldTraceSeconds+=milliseconds/1000.0;
    }
    const auto publishTreatmentSubject=[&] {
        render::PublishNativeVisualTreatmentSubject(window.Device(),s.TreatmentSubject());
    };
    publishTreatmentSubject(); // Startup/arrest NIS can return before the world draw.
    if(s.dispatchSpeech&&(s.PoliceActive()||s.dispatchSpeech->HasPendingAudio())) {
        const bool paused=s.screens.Paused()||s.screens.ResultsActive();
        const float gain=s.screens.Settings().audioGains[0]*s.screens.Settings().audioGains[1];
        // Speech collections live in the initialized population's db vault.
        // The race route owns gameplay vaults and has no speech metadata.
        const auto& attributes=s.police.DispatchSpeechAttributes();
        if(!s.dispatchSpeech->Pump(unsigned(copy::publishedWorldClockTicks),paused,gain,attributes,error))return false;
        while(const unsigned status=s.dispatchSpeech->TakeStatus())
            s.dispatchSpeech->Acknowledge(status,s.PoliceActive()&&s.police.DispatchSpeechStatus(status));
    }
    if(s.finalCallActive){
        s.finalCallAudio.SetVolume(s.screens.Settings().audioGains[0]*s.screens.Settings().audioGains[1]);
        if(!s.finalCallAudio.Pump(s.screens.Paused(),error))return false;
        if(s.finalCallAudio.Finished()){s.finalCallAudio.Stop();s.finalCallActive=false;}
    }
    const auto selectedRate=platform::SelectedSimulationRate();
    if(selectedRate!=s.simulationRate) {
        s.scheduler.SetStep(1.f/static_cast<float>(selectedRate));
        s.simulationRate=selectedRate;
        LogInfo("Driving simulation frequency: %u Hz",selectedRate);
    }
    // Scheduler642E60 samples the preceding completed presentation. It still
    // consumes that clock while pause/NIS workers do no driving work.
    float cameraSeconds;
    const unsigned steps=s.scheduler.OfflineFrameStepsAt(
        std::bit_cast<unsigned>(copy::publishedWallClockTicks),cameraSeconds);
    const auto& arrest=s.police.Pursuit();
    s.speedbreaker.Context(bool(s.startupScene)||bool(s.arrestScene)||bool(s.finalStart&&!s.finalStart->Begun())||s.StartupCameraActive()||s.pursuitMoment.Active()||bool(s.safehouseDrive)||bool(s.scriptedExit)||
        arrest.phase==ai::NativePursuitPhase::Busted);
    if((s.FreeRoam()||s.RaceBusted())&&arrest.phase==ai::NativePursuitPhase::Busted&&arrest.resultReady&&!s.arrestPresented) {
        s.pursuitMoment.Cancel(s.player);
        if(!s.arrestScene) {
            // Finish the outgoing HUD frame before loading the arrest banks.
            // FadeScreenOn 62C9A0 selects the immediate blackout surface.
            const auto* source=s.packages->Materialize("FadeScreen.fng",error);
            if(!source)return false;
            auto fade=*source;
            auto* surface=fade.FindHash(0x027ff2dcu);
            if(!surface || !surface->SelectScript(0x5079c8f8u)) {
                error="arrest loading surface is missing";return false;
            }
            if(!window.Begin()){error="cannot begin arrest loading frame";return false;}
            const bool drawn=s.globalLayer.Render(window,fade,*s.textures,*s.text);
            if(!window.End(false)||!drawn){error="cannot present arrest loading frame";return false;}
            std::string sceneName;
            if(!nis::ReadNativeArrestScene(s.root,arrest.heat,sceneName,error))return false;
            std::vector<nis::NativeActivityCarBinding> actors{{"ZPM_Car1",&s.player,&s.playerRenderer}};
            unsigned cop=s.police.Count();
            float distance=std::numeric_limits<float>::max();
            for(unsigned i=0;i<s.police.Count();++i) {
                if(!s.police.IsPursuing(i))continue;
                const auto& a=s.police.State(i).body;
                const auto& b=s.player.State().body;
                const float gap=std::hypot(a[12]-b[12],a[13]-b[13],a[14]-b[14]);
                if(gap<distance){cop=i;distance=gap;}
            }
            if(cop<s.police.Count()) {
                const unsigned index=1+s.ActiveOpponents()+s.traffic.Count()+cop;
                actors.push_back({"ZPM_Cop1",s.field.at(index),s.trafficRenderers.at(s.police.Ride(cop).physicsKey).get()});
            }
            auto scene=std::make_unique<nis::NativeActivitySceneRenderer>();
            if(!scene->LoadArrest(s.root,sceneName,actors,s.world,error))return false;
            scene->SetVolume(s.screens.Settings().audioGains[0]);
            s.arrestScene=std::move(scene);
            LogInfo("Native arrest NIS selected: scene=%s",sceneName.c_str());
        }
        s.engineAudio.Pause(true);
        const auto drawOverlay=[&](unsigned cutOverlay) {
            if(cutOverlay!=3){s.bustedOverlayStarted=false;return true;}
            if(!s.bustedOverlayStarted) {
                const auto* source=s.packages->Materialize("BUSTED_OVERLAY.fng",error);
                if(!source)return false;
                s.bustedOverlay=*source;
                frontend::native::SetArrestTicker(s.bustedOverlay,*s.text,arrest);
                s.bustedEvents.Clear();
                s.bustedEvents.Dispatch(s.bustedOverlay,{frontend::native::NativePackageRegistry::NameHash("INITIALIZE_SCREEN")});
                s.bustedOverlayStarted=true;
            }
            s.bustedEvents.Advance(s.bustedOverlay,milliseconds);
            return s.globalLayer.Render(window,s.bustedOverlay,*s.textures,*s.text);
        };
        if(!s.arrestScene->Render(window,s.world,*s.textures,milliseconds,error,drawOverlay))return false;
        if(s.arrestScene->Finished()) {
            s.arrestScene.reset();
            s.arrestPresented=true;
            // Arrest NIS placed the borrowed vehicle on the road. Publish
            // its new chase view before the restricted menu freezes the world.
            s.camera.Reset();
            const auto anchor=s.player.CameraAnchorFrame();
            s.camera.SetShakeSource(s.player.CameraShakeInputs(s.world.Collision()));
            s.camera.Update(milliseconds/1000.f,anchor.data(),s.player.State().velocity.data(),
                window.Width(),window.Height(),s.world.Scene());
            if(s.RaceBusted())s.screens.Busted(!s.finalPursuit&&s.launch.mode==NativeDriveMode::CareerRace && s.launch.careerBin<=15 && s.launch.event.group!=16,
                s.launch.mode==NativeDriveMode::ChallengeSeries);
            LogInfo("Native arrest NIS completed");
        }
        return true;
    }
    if(s.startupScene){
        s.engineAudio.Pause(true);
        const auto* surface=s.worldFade?s.worldFade->FindHash(0x027ff2dcu):nullptr;
        const nis::NativeActivitySceneFade fade{
            surface&&surface->currentScriptHash==0x5079c8f8u,
            [&](unsigned script){return s.SelectWorldFade(script,error);}};
        const auto overlay=[&](unsigned){return s.RenderWorldFade(window,milliseconds,error);};
        const auto scriptedTasks=[&](float step){
            if(!s.OpenWorld()&&!s.drag&&!s.intro.rollingStart)s.opponents.AdvanceScriptedTasks(step);
        };
        const nis::NativeActivitySceneTaskEvents events{
            [&]{if(s.drag)s.gridStartup.Collect();},
            [&]{
                if(!s.drag)return true;
                if(!s.DrainGridStartup(error))return false;
                if(s.startupScene->Finished()&&!s.startupNisCompletionQueued){
                    s.gridStartup.NisFinished();s.startupNisCompletionQueued=true;
                }
                return true;
            }};
        if(!s.startupScene->Render(window,s.world,*s.textures,milliseconds,error,overlay,&fade,scriptedTasks,&events))return false;
        if(s.startupScene->Finished()){
            LogInfo("Native startup NIS completed: scene=%s",s.startupNis.c_str());
            // basicrace.intronis.stateexit calls SaveStartPositions604E90.
            // Restart restores the NIS endpoint, rather than the pre-NIS grid.
            // Non-grid startup paths retain their existing fade handoff.
            // Ordinary grids wait for LoadingComplete/ScriptRaceStartup.
            // Skip's On(kind0) is a preceding, independent event.
            if(!s.gridStartup.Waiting()&&s.worldFade){
                const auto* surface=s.worldFade->FindHash(0x027ff2dcu);
                if(surface&&surface->currentScriptHash==0x5079c8f8u&&
                   !s.SelectWorldFade(0x0161a918u,error))return false;
            }
            for(unsigned bit:{6u,7u,9u,10u})s.engineAudio.ChannelFlag(false,bit);
            s.startupScene.reset();
            if(s.gridStartup.Waiting()&&(!s.drag||!s.startupNisCompletionQueued)){
                s.gridStartup.NisFinished();s.startupNisCompletionQueued=true;
            }
        }
        if(!s.AdvancePlayerSound(milliseconds,error))return false;
        return true;
    }
    if(s.finalPursuit&&s.finalPursuit->Ending()){
        s.engineAudio.Pause(true);
        if(!s.finalScene){
            const nis::NativeActivityCarBinding player{"ZPM_Car1",&s.player,&s.playerRenderer};
            auto scene=std::make_unique<nis::NativeActivitySceneRenderer>();
            if(!scene->LoadEnding(s.root,s.finalPursuit->EndingScene(),s.finalPursuit->EndingMarker(),
                std::span(&player,1),s.world,error))return false;
            scene->SetVolume(s.screens.Settings().audioGains[0]);s.finalScene=std::move(scene);
        }
        if(!s.finalScene->Render(window,s.world,*s.textures,milliseconds,error))return false;
        if(s.finalScene->Finished()){
            // Only a presented terminal resource frame delivers NISComplete.
            s.finalPursuit->EndingComplete();s.finalScene.reset();
        }
        return true;
    }
    if(std::exchange(s.movieFadePending,false)) {
        // ScriptRaceStartup releases the movie blackout when the pursuit is ready.
        if(s.finalStart&&!s.finalStart->Begun()) {
            if(!s.SelectWorldFade(0x5079c8f8u,error))return false;
        } else if(!DismissWorldFade(error))return false;
    }
    // SelectLayout6CFAD0/SingleRaceHudWanted595D40 consumes the preceding published HUD mask.
    const bool previousHudFeatures=s.screens.HudFeaturesActive();
    using Action=input::native::DrivingAction;
    const auto controls=window.ReadDrivingInput();
    const bool safehouseInput=s.SafehouseEligible()&&!s.screens.Paused()&&!s.screens.ResultsActive();
    s.safehouseZones.Update(s.player,s.scheduler.step,safehouseInput,s.launch.careerBin);
    if(const auto* zone=s.safehouseZones.Contact();zone&&s.screens.SafehouseInvitationReady()&&
       controls[Action::EngageEvent].pressed) {
        // MenuZoneTrigger::RequestAction58C640 emits kind2/MainMenu_Sub.
        // Keep the selected authored respawn alive until the frontend saves
        // both selections, before releasing the world and opening the garage.
        s.safehouseArrival=zone->respawnKey;
        s.police.EnterSafehouse();
        s.returning=true;
        LogInfo("Safehouse entered: trigger=%08x respawn=%08x",zone->collectionKey,zone->respawnKey);
        return true;
    }
    const auto action=s.screens.TakeAction();
    if(action==RaceScreenAction::CloseSpeedCamera){
        // FinishSpeedTrap5A7EA0 clears channel 12. Destroy releases the photo mix.
        s.engineAudio.ChannelFlag(false,12);
        s.engineAudio.ChannelFlag(false,1);
        s.finishCamera.reset();s.finishCameraName.clear();s.camera.Reset();
        s.speedCameraSaveRequested=s.photographedCamera.has_value();
    }
    if(action==RaceScreenAction::PerformanceTuning)
        return s.screens.OpenPerformanceTuning(*s.packages,*s.text,*s.textures,s.performanceTuning,error);
    if(action==RaceScreenAction::ReturnToFreeRoam) {
        s.abandonBustedRace=s.RaceBusted() && s.arrestPresented && s.launch.mode==NativeDriveMode::CareerRace;
        return s.abandonBustedRace || s.AbandonToFreeRoam(window,error);
    }
    if(action==RaceScreenAction::ReturnToFrontend) {LogInfo("Native race returning: elapsed=%.3f finished=%u",s.elapsed,unsigned(s.progress.finished));s.returning=true;return true;}
    if(action==RaceScreenAction::Restart) {
        // The PhotoFinish mix can be active even without a named camera track.
        s.engineAudio.ChannelFlag(false,1);
        s.finishCamera.reset();
        s.finishCameraName.clear();
        s.challengePartsNoticePending=s.challengePartsAward=false;
        if(s.drag && !s.PoliceActive() && !s.intro.rollingStart)return s.RestartDrag(window,error);
        const auto root=s.root;
        const auto launch=s.launch;
        const auto settings=s.screens.Settings();
        const auto playerName=s.playerName;
        const bool showSafehouse=s.showSafehouseOnMap;
        const unsigned mapCategories=s.mapCategories;
        const unsigned optionsPlayer=s.optionsPlayer;
        auto* catalog=s.catalog;
        auto* packages=s.packages;
        auto* text=s.text;
        auto* textures=s.textures;
        state_.reset();
        if(!Start(window,root,launch,*catalog,*packages,*text,*textures,error,{},playerName)) return false;
        state_->musicPathResetPending=true;
        state_->screens.SetSettings(settings);
        state_->showSafehouseOnMap=showSafehouse;
        state_->mapCategories=mapCategories;
        state_->screens.SetMinimapFacilityMask(mapCategories);
        state_->optionsPlayer=optionsPlayer;
        return state_->ApplySettings(error);
    }
    if(s.screens.TakeSettingsChanged()) {
        if(!s.ApplySettings(error))return false;
        s.optionsChanged=true;
    }
    const bool awaitingStart=s.finalStart&&!s.finalStart->Begun();
    if(!s.screens.ResultsActive() && !s.screens.Paused() && action!=RaceScreenAction::Resume &&
       controls[Action::Pause].pressed && !awaitingStart && !s.StartupCameraActive() && !s.pursuitMoment.Active()) s.screens.Pause();
    const bool scriptedPostRace=(s.scriptedExit&&s.scriptedExit->PostRace())||
        (s.finalPursuit&&s.finalPursuit->Failed())||
        (s.safehouseDrive&&s.safehouseDrive->AtTarget());
    // FE Pause525760/Resume525790 own flag16, separately from the PCM
    // suspension used by an activity or a post-race presentation.
    s.engineAudio.ChannelFlag(s.screens.Paused(),16);
    s.engineAudio.Pause(s.screens.Paused() || s.screens.ResultsPauseSimulation() || scriptedPostRace);
    if((s.screens.Paused()||s.screens.ResultsPauseSimulation()||scriptedPostRace) &&
       !s.momentAudio.GameBreaker(s.root,s.speedbreaker.Active(),false,s.player.Attributes(),error))return false;
    if((s.screens.Paused()||s.screens.ResultsPauseSimulation()||scriptedPostRace) &&
       !s.momentAudio.Update(milliseconds/1000.0f,s.player.State().body.data()+12,true,s.sirens,error))return false;
    if(!s.countdownAudio.Pump(s.screens.Paused()||s.screens.ResultsPauseSimulation()||scriptedPostRace,error))return false;
    if(s.screens.Paused()||s.screens.ResultsPauseSimulation()||scriptedPostRace) {
        s.pendingPlayerShift=0;
        if(!s.AdvancePlayerSound(milliseconds,error))return false;
        // RefreshLevels4EC0B0 consumes Common's five transient inputs even
        // while PhotoFinish holds simulation. Keep the pulse through the
        // player MixMap read above, then release it for the next UI tick.
        if(s.screens.PhotoFinishSummaryVisible())
            s.momentAudio.MixParameters().EndCommonUpdate();
    }
    if(s.drag) {
        if(s.screens.Paused()||s.screens.ResultsActive()||scriptedPostRace)s.dragInput.ClearControls();
        else s.dragInput.PollInput(controls);
    }
    float worldSeconds=0;
    double sceneryFrameCpuWallMs=0;
    unsigned sceneryFrameSteps=0;
    if(!s.screens.Paused() && !s.screens.ResultsPauseSimulation() && !scriptedPostRace) {
        if(s.started&&controls[Action::Gamebreaker].pressed)s.speedbreaker.Toggle();
        if(!s.StartupCameraActive() && !s.pursuitMoment.Active() && !s.camera.PursuitCameraActive() && controls[Action::ChangeCamera].pressed) {
            if(!s.camera.Cycle(error))return false;
            auto settings=s.screens.Settings();
            settings.camera=s.camera.Mode();s.appliedCamera=settings.camera;
            s.screens.SetSettings(settings);
            s.optionsChanged=true;
        }
        s.camera.LookBack(!s.StartupCameraActive() && !s.pursuitMoment.Active() && !s.camera.PursuitCameraActive() && controls[Action::LookBack].held);
        // FetchInput6A8870 drains queued gear commands on the simulation
        // step. A presentation with zero steps still samples keyboard edges.
        if(s.drag && s.started && !s.pursuitMoment.Active())s.drag->QueueTurns(controls.dragTurns);
        const int shiftCommand=controls.ShiftCommand();
        if(awaitingStart || s.StartupCameraActive() || s.pursuitMoment.Active() || (s.drag&&!s.started))
            s.pendingPlayerShift=0;
        else if(shiftCommand)s.pendingPlayerShift=shiftCommand;
        car::DrivingControls vehicleInput{controls.throttle,controls.brake,controls.steering,
            controls.handbrake,controls[Action::Nos].held,s.pendingPlayerShift};
        if(steps)s.pendingPlayerShift=0;
        const car::DrivingWorld world{s.world.Scene(),s.world.Collision()};
        if(s.started && !s.StartupCameraActive() && !s.pursuitMoment.Active() && !s.camera.PursuitCameraActive() && controls[Action::Reset].pressed) {
            std::string reason;
            const bool resident=!s.OpenWorld() || s.world.UpdateCollisionPositions(
                std::span(&s.recovery.RecoveryPosition(),1),reason);
            const bool recovered=resident && s.recovery.Recover(s.progress,s.player,world,reason);
            if(recovered) {
                s.speedbreaker.Cancel();
                s.progress.placed=false;
                s.camera.Reset();
            } else LogInfo("Race car reset unavailable: %s",reason.c_str());
        }
        const float cameraTimeTarget=s.camera.Frame().projectionCC;
        if(s.started && s.knockout)s.knockout->Begin();
        for(unsigned step=0;step<steps && (!s.RaceOver()||s.scriptedExit) &&
            !(s.scriptedExit&&s.scriptedExit->PostRace())&&!(s.finalPursuit&&s.finalPursuit->Ending())&&!(s.safehouseDrive&&s.safehouseDrive->AtTarget());++step) {
            platform::perf::ScopeStage simulationStage(platform::perf::Stage::Scheduler);
            // SimSystem::UpdateController invokes 6F4D10 on each fixed step,
            // reading the primary view published by the preceding animation.
            const float simulationScale=s.speedbreaker.ManageTime(s.scheduler.step,cameraTimeTarget);
            const float dt=s.scheduler.step*simulationScale;
            if(s.worldTrace)++s.worldTraceStep;
            // CollectObjectLists retires the NIS before AdvanceStep. The
            // completion envelope is delivered only in the later event drain.
            s.gridStartup.Collect();
            // SimSystem::Update advances the clock before running simulation tasks.
            sim::SimulationClock::AdvanceStep(std::bit_cast<unsigned>(dt));
            worldSeconds+=dt;
            if(s.PoliceActive()){
                s.police.AdvancePerpSpeechClock(dt,s.scheduler.step);
            }
            // RaceStatus5EEA60 waits for pending scripted police before the
            // race script releases the player. The simulation clock and the
            // vehicle acquisition tasks continue during these world frames.
            if((awaitingStart||s.gridStartup.Waiting()) && s.police.AuthoredPursuitPending()){
                if(!s.police.StepAuthoredPursuit(dt,s.scheduler.step,world,s.player,error)||
                   !s.RefreshTraffic(window,error))return false;
            }
            if(s.drag&&s.gridStartup.Waiting()){
                // A retired NIS leaves the body in SetAnimating(false). Its
                // ordinary dynamics precede Lua's queued placement publication.
                for(auto* vehicle:s.resultVehicles)if(vehicle)vehicle->StepUnanimated(dt,world);
                if(!s.DrainGridStartup(error))return false;
                continue;
            }
            const bool ordinaryGridRace=!s.OpenWorld()&&!s.drag&&!s.intro.rollingStart&&!awaitingStart&&!s.StartupCameraActive();
            if(ordinaryGridRace) {
                s.player.SetStaging(!s.started&&!s.gridStartup.Waiting());
                if(!s.player.BeginDrivingStep(dt,world)) {error="player race dynamics could not begin";return false;}
            }
            if(s.drag && !s.pursuitMoment.Active() && !s.StartupCameraActive())
                vehicleInput=s.dragInput.Record();
            if(!s.started||awaitingStart){
                // Ordinary AIActionRace remains live during the grid countdown;
                // its VehicleState::staging arm publishes the opening target.
                // Drag owns a separate staged launch; rolling starts are live.
                if(ordinaryGridRace) {
                    s.player.FetchPlayerControls(controls,vehicleInput);
                    s.player.Step(dt,vehicleInput,world);vehicleInput.shift=0;
                    const bool staged=!s.gridStartup.Waiting();
                    if(!s.opponents.Step(dt,world,s.player,s.progress,error,staged,!staged))return false;
                    // Gameplay task priority13 follows detailed racer tasks.
                    // Its readiness poll queues MLoadingComplete for this drain.
                    s.PollGridLoading();
                    if(!s.DrainGridStartup(error))return false;
                }
                if(s.drag) {
                    s.player.StepDragLaunch(dt,vehicleInput,world);
                    // ExecuteWorld/FetchInput follows the vehicle engine task.
                    s.dragInput.FetchInput([&](const auto& frame,auto& next){s.player.FetchPlayerControls(frame,next,true);});
                    s.screens.DragShiftEvents(s.player.ShiftEvents(),s.player.DragsterLastShiftGrade());
                }
                continue;
            }
            for(std::size_t i=0;i<s.field.size();++i)
                std::copy_n(s.field[i]->State().body.data()+12,3,s.collisionPositions[i].begin());
            if(!s.world.UpdateCollisionPositions(s.collisionPositions,error))return false;
            // PVehicle67EE20 runs RBVehicle's frame phase before the behavior
            // force/Engine task. Drag retains that owner after the Lua release.
            if(s.drag && !s.pursuitMoment.Active() && !s.StartupCameraActive() &&
               !s.player.BeginDrivingStep(dt,world)) {
                error="drag player race dynamics could not begin";return false;
            }
            if(s.pursuitMoment.Active()) {
                if(!s.pursuitMoment.Drive(dt,s.player,vehicleInput,error))return false;
            } else if(!s.StartupCameraActive() && !s.drag) {
                s.player.FetchPlayerControls(controls,vehicleInput);
            }
            if(s.drag&&!s.pursuitMoment.Active()) {
                // InputPlayerDrag::FetchInput 6A8E70 applies the same
                // direction and low-speed brake assists before lane guidance.
                car::DrivingControls guided;
                if(!s.drag->Update(dt,s.progress.CurrentLeg(s.route),vehicleInput,s.player,guided,error))return false;
                vehicleInput=guided;
            }
            if(s.StartupCameraActive()) {
                if(!s.player.StepWithDriver(dt,vehicleInput,world,*s.finalStart,error))return false;
            } else s.player.Step(dt,vehicleInput,world);
            s.speedbreaker.Advance(dt,s.scheduler.step);
            vehicleInput.shift=0;
            if(!s.OpenWorld() && !s.opponents.Step(dt,world,s.player,s.progress,error)) return false;
            if(s.trafficEnabled && !s.traffic.Step(dt,world,s.player,error))return false;
            if(s.PoliceActive() &&
                !s.police.Step(dt,world,s.player,s.traffic,error,step==0,s.scheduler.step,s.pursuitMoment.Active()))return false;
            if(s.PoliceActive()) {
                // SoundAI's task observes the manager's newly rounded countdown.
                const unsigned speechTick=unsigned(copy::publishedWorldClockTicks);
                if(s.dispatchSpeech&&s.dispatchSpeech->TaskDue(speechTick)) {
                    auto input=s.police.DispatchSpeechInput(s.player.State());
                    input.pursuitRace=!s.OpenWorld()&&s.dispatchPursuitRace;
                    input.dday=!s.OpenWorld()&&s.dispatchDDay;
                    if(!s.dispatchSpeech->Observe(speechTick,input,error))return false;
                }
            }
            for(const auto& prop:s.police.TakeRoadblockProps())
            {
                if(!s.world.SpawnRoadblockProp(window,prop.identity,prop.resource,prop.collectionKey,prop.pose,prop.spikes,error))return false;
                if(s.worldTrace)LogInfo("World prop: session=%u frame=%u step=%u mono=%.6f action=spawn identity=%u resource=%s key=%08x pos=%.6f,%.6f,%.6f spikes=%u",
                    s.worldTraceSession,s.worldTraceFrame,s.worldTraceStep,WorldTraceMonotonicSeconds(),prop.identity,
                    prop.resource.c_str(),prop.collectionKey,prop.pose[12],prop.pose[13],prop.pose[14],unsigned(prop.spikes));
            }
            const auto removedProps=s.police.TakeRemovedRoadblockProps();
            s.world.RemoveRoadblockProps(removedProps);
            if(s.worldTrace)for(unsigned identity:removedProps)
                LogInfo("World prop: session=%u frame=%u step=%u mono=%.6f action=remove identity=%u",
                    s.worldTraceSession,s.worldTraceFrame,s.worldTraceStep,WorldTraceMonotonicSeconds(),identity);
            if(!s.RefreshTraffic(window,error))return false;
            car::NativeDrivingVehicle::ResolveContacts(s.field);
            if(s.PoliceActive())s.police.ResolveHelicopterContacts(s.field,&s.player);
            // WTrigger/Smackable simulation belongs to every driving race.
            // Police availability only gates pursuit notifications below.
            const auto sceneryBegin=s.worldTrace?std::chrono::steady_clock::now():std::chrono::steady_clock::time_point{};
            const bool sceneryOk=s.world.StepSceneryPhysics(dt,s.field,error);
            if(s.worldTrace) {
                const double cpuWallMs=std::chrono::duration<double,std::milli>(
                    std::chrono::steady_clock::now()-sceneryBegin).count();
                sceneryFrameCpuWallMs+=cpuWallMs;
                ++sceneryFrameSteps;
                LogInfo("World sceneryStep: session=%u frame=%u step=%u mono=%.6f cpuWallMs=%.6f cars=%zu ok=%u",
                    s.worldTraceSession,s.worldTraceFrame,s.worldTraceStep,WorldTraceMonotonicSeconds(),
                    cpuWallMs,s.field.size(),unsigned(sceneryOk));
            }
            if(!sceneryOk)return false;
            if(s.drag && !s.pursuitMoment.Active() && !s.StartupCameraActive()) {
                // InputPlayerDrag publishes the entire record after dynamics,
                // including the selector and assistance side effects.
                s.dragInput.FetchInput([&](const auto& frame,auto& next){s.player.FetchPlayerControls(frame,next,true);});
                s.screens.DragShiftEvents(s.player.ShiftEvents(),s.player.DragsterLastShiftGrade());
            }
            // All post-contact owners, including scenery, have delivered damage.
            if(s.drag && !s.dragTotalled && s.player.DragsterTotalled()) {
                s.dragTotalled=true;
                // EVehicleDestroyed63BFA0 disables an active LocalPlayer
                // GameBreaker through controls slots40/50 after contact delivery.
                s.speedbreaker.Cancel();
            }
            if(s.worldTrace) {
                for(unsigned i=0;i<s.field.size();++i)
                    for(const auto& contact:s.field[i]->CollisionEvents())
                        LogInfo("World collision: session=%u frame=%u step=%u mono=%.6f fieldIndex=%u first=%zx second=%zx flags=%08x point=%.6f,%.6f,%.6f normal=%.6f,%.6f,%.6f magnitude=%.6f firstImpact=%.6f secondImpact=%.6f",
                            s.worldTraceSession,s.worldTraceFrame,s.worldTraceStep,WorldTraceMonotonicSeconds(),i,
                            std::size_t(contact.firstIdentity),std::size_t(contact.secondIdentity),contact.flags,
                            contact.point.values[0],contact.point.values[1],contact.point.values[2],
                            contact.normal.values[0],contact.normal.values[1],contact.normal.values[2],
                            contact.magnitude,contact.firstImpact,contact.secondImpact);
                for(const auto& contact:s.world.SceneryContacts())
                    LogInfo("World sceneryContact: session=%u frame=%u step=%u mono=%.6f identity=%zx key=%08x cost=%d ownerMissing=%u player=%u",
                        s.worldTraceSession,s.worldTraceFrame,s.worldTraceStep,WorldTraceMonotonicSeconds(),
                        std::size_t(contact.identity),contact.collectionKey,contact.costToState,
                        unsigned(contact.sourceOwnerMissing),unsigned(contact.directPlayerContact));
                for(unsigned identity:s.world.SpikeHits())
                    LogInfo("World spikeHit: session=%u frame=%u step=%u mono=%.6f identity=%u",
                        s.worldTraceSession,s.worldTraceFrame,s.worldTraceStep,WorldTraceMonotonicSeconds(),identity);
            }
            if(s.PoliceActive()) {
                for(unsigned identity:s.world.SpikeHits())s.police.ReportSpikeHit(identity);
                for(const auto& request:s.world.SceneryMomentStreams())
                    if(!s.momentAudio.Offer(s.root,request,s.player.Attributes(),error))return false;
                for(const auto& request:s.world.SceneryRaceNisEvents())
                    if(!s.pursuitMoment.Offer(s.root,request,*s.world.Archive(),*world.scene,
                        s.player,s.police,s.world.LastGameplayMoment(),s.screens.Settings().gameplay[1]!=0,error))return false;
                for(const auto& zone:s.world.SceneryBreakerZones()) {
                    s.police.QueueBreakerZone(zone.centre.data(),zone.radius,zone.duration);
                    // EBreakerStopCops620DF0 also clears actual kind12 icons.
                    s.screens.ClearMinimapBreakerIcons(zone.centre.data(),20.f);
                }
                for(const auto& contact:s.world.SceneryContacts())s.police.ReportPropertyDamage(contact.costToState,contact.sourceOwnerMissing,contact.directPlayerContact);
                const auto traffic=std::span(s.field).subspan(1+s.ActiveOpponents(),s.traffic.Count());
                s.police.ReportPlayerCollisions(s.player,traffic);
            }
            s.elapsed+=dt;
            if(s.pursuitChallenge)s.pursuitChallenge->Observe(dt,s.police.Pursuit());
            s.statistics.Observe(s.player.State().velocity,dt,s.elapsed);
            for(unsigned i=0;i<s.opponents.Count();++i)
                if(s.opponents.Progress(i).finished && !s.finishTimes[i]) s.finishTimes[i]=s.elapsed;
            const auto lap=s.progress.lap;
            const auto target=s.progress.nextPoint;
            const bool wasFinished=s.progress.finished;
            // The open-world group handles a physical TriggerEnter from the player.
            if(s.FreeRoam()&&!s.speedCameras.empty()&&!s.photographedCamera&&!s.safehouseDrive&&
               !s.player.PlayerAIControlled()&&!s.screens.ResultsActive()) {
                const NativeTriggerSweep sweep(s.player,dt);
                for(auto it=s.speedCameras.begin();it!=s.speedCameras.end();++it) {
                    const bool inside=it->radius>0?sweep.TouchesCylinder(it->placement,it->radius):
                        NativeVehicleTouchesRaceTrigger(s.player,it->placement,dt);
                    const bool entered=inside&&!it->touching;it->touching=inside;
                    if(!entered)continue;
                    const float kmh=math::WithPrecision([&]<class Real>(){
                        return math::StoreCalculation32(Real(s.player.State().speed)*Real(3.6f));
                    });
                    if(!(kmh>it->thresholdKmh)){s.screens.PublishSlowSpeedCamera();continue;}
                    s.photographedCamera=*it;s.photographedSpeed=kmh;
                    const float measured=math::WithPrecision([&]<class Real>(){
                        return math::StoreCalculation32(Real(kmh)*Real(.27778f));
                    });
                    s.finishCameraName="DefaultSpeed";
                    s.engineAudio.ChannelFlag(true,15); // PhotoFinishScreen::Initialize, CinemSlow
                    s.screens.ShowSpeedCamera(measured,it->bounty);
                    LogInfo("Speed camera triggered: key=%08x speedKmh=%.6f bounty=%d",it->key,kmh,it->bounty);
                    if(it->completesOnHit)s.speedCameras.erase(it);
                    break;
                }
            }
            if(!s.OpenWorld() && !s.progress.Update(s.route,s.player,dt,error)) return false;
            if(!wasFinished && s.progress.finished)
                s.statistics.Record().finishSpeed=RacerFinishSpeed(s.player.State().velocity.data());
            if(s.tollbooth)s.tollbooth->Observe(target,s.progress.nextPoint,s.elapsed,s.progress.finished);
            if(s.speedtrap){
                for(unsigned i=0;i<s.opponents.Count();++i)
                    s.speedtrap->Observe(i+1,*s.field[i+1],s.opponents.Progress(i),dt,s.elapsed);
                s.speedtrap->Observe(0,s.player,s.progress,dt,s.elapsed);
                for(const auto& notice:s.speedtrap->TakeNotices())if(!notice.racer)
                    s.screens.PublishSpeedtrapNotice(notice.metresPerSecond);
                s.speedtrap->Tick(s.elapsed);
                if(s.progress.finished)s.speedtrap->Finalize();
            }
            s.ObserveSplits();
            if(s.knockout){
                // Opponent progress publishes inside Step, before the player's
                // route update. Preserve that order for same-step lap notices.
                for(unsigned i=0;i<s.opponents.Count();++i)
                    if(!s.knockout->Observe(i+1,s.opponents.Progress(i),error))return false;
                if(!s.knockout->Observe(0,s.progress,error))return false;
                for(unsigned racer:s.knockout->TakeEliminations()){
                    LogInfo("Lap knockout eliminated racer %u at %.3f, position %u",racer,s.elapsed,s.knockout->Position(racer));
                    if(racer){s.opponents.Eliminate(racer-1);s.fieldDirty=true;}
                }
                if(s.fieldDirty && !s.RefreshTraffic(window,error))return false;
            }
            if(s.trace && (target!=s.progress.nextPoint || lap!=s.progress.lap)) {
                LogInfo("Race marker crossed: target=%u distance=%.1f elapsed=%.2f",target,s.progress.distance,s.elapsed);
                for(unsigned i=0;i<s.opponents.Count();++i)
                    LogInfo("Race opponent: model=%s distance=%.1f next=%u speed=%.2f",
                        s.opponents.Ride(i).modelName.c_str(),s.opponents.Progress(i).distance,
                        s.opponents.Progress(i).nextPoint,s.opponents.State(i).speed);
            }
            s.recovery.Observe(s.progress,s.player.State(),world);
            if(s.scriptedExit&&!s.scriptedExit->Step(dt,s.player,error))return false;
            if(s.finalPursuit){
                if(!s.finalPursuit->Step(dt,s.player,error))return false;
                const auto events=s.finalPursuit->TakeEvents();
                if(events.openDoor&&!s.world.DisableSceneryGroup(s.finalPursuit->DoorGroup(),error))return false;
                if(events.showDestination)s.finalDestination=true;
                if(events.hideDestination)s.finalDestination=false;
                for(unsigned call:events.calls)s.finalCalls.push_back(call);
                if(events.totalled)s.screens.Busted(false,true);
            }
            if(s.safehouseDrive)s.safehouseDrive->Step(dt,s.player);
            if(s.progress.lap!=lap) {
                s.statistics.CompleteLap(s.elapsed);
                s.lapStart=s.elapsed;
            }
            s.ObserveResultStatistics(dt);
        }
        // Scheduler::FinishFrame drains even when this frame had no steps.
        if(!s.DrainGridStartup(error))return false;
        // Only a completed render preparation releases the cached instance
        // for the next cop-manager task (PVehicle::IsLoading6691D0).
        while(const auto* ride=s.police.PendingAuthoredPursuitRide()){
            if(!s.PreparePopulationCar(window,*ride,error))return false;
            s.police.CompleteAuthoredPursuitVehicle();
        }
        const auto& player=s.player.State();
        const bool traceSample=s.worldTrace && s.worldTraceSeconds>=s.nextWorldTrace;
        if(traceSample)s.nextWorldTrace=s.worldTraceSeconds+.2;
        if(s.trace && (s.elapsed >= s.nextTrace || s.progress.finished)) {
            LogInfo("Race sample: pos=%.3f,%.3f,%.3f forward=%.4f,%.4f speed=%.3f lap=%u point=%u",
                    player.body[12],player.body[13],player.body[14],player.body[8],player.body[10],player.speed,s.progress.lap,s.progress.nextPoint);
            s.nextTrace=s.elapsed+.2;
        }
        RaceHudState hud;
        hud.speedbreakerLevel=s.speedbreaker.Level();hud.speedbreakerActive=s.speedbreaker.Active();
        // ReadVehicleHeat56F7B0 supplies the selected career car's saved
        // heat in races too, where no live police population is initialized.
        if(s.launch.mode==NativeDriveMode::CareerRace)
            hud.pursuitHeat=s.launch.ride.hasCareerHeat?s.launch.ride.heat:1.f;
        if(s.PoliceActive()) {
            const auto& pursuit=s.police.Pursuit();
            hud.busted=pursuit.phase==ai::NativePursuitPhase::Busted;
            hud.inPursuit=hud.busted || pursuit.phase==ai::NativePursuitPhase::Pursuit || pursuit.phase==ai::NativePursuitPhase::Cooldown;
            hud.pursuitInfractions=pursuit.infractions;
            hud.pursuitSeconds=pursuit.duration;
            hud.pursuitBounty=pursuit.bounty;
            for(unsigned i=0;i<s.police.Count();++i)
                if(s.police.IsPursuing(i))++hud.pursuitCops;
            hud.pursuitCopsDamaged=pursuit.copsDamaged;
            hud.pursuitCopsDestroyed=pursuit.copsDestroyed;
            hud.pursuitCostToState=pursuit.CostToState();
            hud.pursuitHeat=s.police.Heat();
            hud.pursuitMeter=hud.busted?1.f:pursuit.pursuitMeter;
            hud.cooldownProgress=pursuit.cooldownProgress;
        }
        hud.freeRoam=s.OpenWorld();
        hud.pursuitRace=s.pursuitRace;
        if(s.FreeRoam())hud.neighbourhoodName=s.world.NeighbourhoodName(player.body.data()+12);
        hud.metric=s.screens.Settings().metric;
        hud.speedMetresPerSecond=player.speedometer;
        hud.nitrousCharge=player.nitrousCharge;hud.inductionPressure=s.player.InductionPressure();
        hud.engineRpm=player.rpm;hud.gear=player.gear;
        const auto& engine=s.player.Attributes().Record(attrib::ReferenceKey::Engine).bytes;
        if(engine.size()>=0x5c) {
            unsigned maximum=0,redline=0;
            __builtin_memcpy(&maximum,engine.data()+0x54,4);
            __builtin_memcpy(&redline,engine.data()+0x58,4);
            hud.maximumRpm=std::bit_cast<float>(maximum);
            hud.redlineRpm=std::bit_cast<float>(redline);
        }
        hud.laps=s.route.Laps();hud.lap=std::min(s.progress.lap+1,hud.laps);
        hud.trackLength=s.route.Length();
        hud.racers=s.opponents.Count()+1;
        hud.elapsedSeconds=s.elapsed;hud.lapSeconds=s.elapsed-s.lapStart;
        hud.speedtrap=bool(s.speedtrap);
        if(s.drag){hud.drag=true;hud.dragHeat=s.player.DragsterHeat();
            hud.dragRpmFraction=s.player.DragsterRpmFraction();hud.dragShiftGrade=s.player.DragsterShiftGrade();}
        if(s.tollbooth){
            hud.tollbooth=true;hud.countdownSeconds=s.tollbooth->Remaining(s.elapsed);
            hud.tollboothsCrossed=s.tollbooth->Crossed(s.progress.finished);
            hud.tollbooths=s.tollbooth->Total();
        }
        hud.progress=s.intro.startPercent+(1-s.intro.startPercent)*s.progress.fraction;hud.circuit=s.route.Closed();
        const auto entrants=s.Entrants();hud.entrants=entrants;
        s.PublishSplits(entrants);
        for(const auto& entrant:entrants)if(entrant.player)hud.position=entrant.position;
        s.screens.Update(hud);
        if(s.pursuitChallenge)if(auto* package=s.screens.HudPackage()){
            const auto& goal=*s.pursuitChallenge;
            PublishNativePursuitChallengeHud(*package,*s.text,goal.Name(),goal.Ordinal(),
                goal.Value(),goal.Target(),goal.Remaining(),goal.Reached());
        }
        if(awaitingStart&&!s.police.AuthoredPursuitPending()) {
            if(!s.finalStart->Begin(error))return false;
            // StartIncoming tests ScreenIsUp before posting FadeScreenOff(0161A918).
            if(s.worldFade) {
                const auto* surface=s.worldFade->FindHash(0x027ff2dcu);
                if(surface&&surface->currentScriptHash==0x5079c8f8u&&
                   !s.SelectWorldFade(0x0161a918u,error))return false;
            }
        }
        if(!s.pursuitCameraError.empty()){error=s.pursuitCameraError;return false;}
        s.camera.SetSimulationTimeScale(s.speedbreaker.TimeScale());
        // 64A680 leaves the previous gameplay view on frames without scheduler time.
        // A newly loaded native view still needs its initial projection.
        if(cameraSeconds>0 || s.camera.ProjectionScale()==0) {
            s.camera.AdvancePursuitDirector(cameraSeconds,s.speedbreaker.Active(),
                !s.StartupCameraActive()&&!s.pursuitMoment.Active());
            if(s.StartupCameraActive()) {
                s.camera.SuspendPursuitCamera();
                if(!s.finalStart->Advance(error,cameraSeconds,s.world.InTunnelStrict()))return false;
                if(const auto* frame=s.finalStart->Frame())
                    s.camera.PublishSceneCamera(frame->camera,cameraSeconds,window.Width(),window.Height());
                else {
                    s.camera.ReturnFromScene();
                    const auto anchor=s.player.CameraAnchorFrame();
                    s.camera.SetShakeSource(s.player.CameraShakeInputs(s.world.Collision()));
                    s.camera.Update(cameraSeconds,anchor.data(),player.velocity.data(),
                        window.Width(),window.Height(),s.world.Scene());
                    s.finalStart->CompleteCameraHandoff();
                }
            } else if(s.pursuitMoment.Active()) {
                s.camera.SuspendPursuitCamera();
                if(!s.pursuitMoment.Advance(cameraSeconds,s.player,error))return false;
                if(const auto* frame=s.pursuitMoment.Frame())
                    s.camera.PublishSceneCamera(frame->camera,cameraSeconds,window.Width(),window.Height());
            } else {
                const auto cameraAnchor=s.player.CameraAnchorFrame();
                s.camera.SetShakeSource(s.player.CameraShakeInputs(s.world.Collision()));
                if(!s.camera.UpdatePursuitCamera(cameraSeconds,cameraAnchor.data(),s.player,s.police,
                    window.Width(),window.Height(),*s.world.Scene()))
                    s.camera.Update(cameraSeconds,cameraAnchor.data(),player.velocity.data(),
                                    window.Width(),window.Height(),s.world.Scene());
            }
        }
        if(s.worldTrace && traceSample) {
            // Read only after population refresh, contacts and camera publication.
            // Population indices describe this snapshot, not persistent car IDs.
            const unsigned sample=++s.worldTraceSample;
            const auto sceneryBodies=s.world.SceneryBodyCounts();
            LogInfo("World scenery: session=%u id=%u frame=%u step=%u bodies=%u active=%u enabledActive=%u frameCpuWallMs=%.6f frameSteps=%u",
                s.worldTraceSession,sample,s.worldTraceFrame,s.worldTraceStep,sceneryBodies.total,
                sceneryBodies.active,sceneryBodies.enabledActive,sceneryFrameCpuWallMs,sceneryFrameSteps);
            constexpr float nearbyRadius=300.f;
            LogInfo("World sample: session=%u id=%u frame=%u step=%u mono=%.6f frameSeconds=%.6f elapsed=%.6f simStep=%.6f scale=%.6f started=%u mode=%u lap=%u point=%u distance=%.3f finished=%u radius=%.0f opponents=%u traffic=%u police=%u trafficRevision=%u policeRevision=%u",
                s.worldTraceSession,sample,s.worldTraceFrame,s.worldTraceStep,WorldTraceMonotonicSeconds(),s.worldTraceSeconds,
                s.elapsed,s.scheduler.step,s.speedbreaker.TimeScale(),unsigned(s.started),unsigned(s.launch.mode),
                s.progress.lap,s.progress.nextPoint,s.progress.distance,unsigned(s.progress.finished),nearbyRadius,
                s.opponents.Count(),s.traffic.Count(),s.police.Count(),s.traffic.Revision(),s.police.Revision());
            const auto traceCar=[&](const char* kind,unsigned index,const NativePlayerCarRide& ride,
                                    const car::DrivingState& state,bool pursuing) {
                const float dx=state.body[12]-player.body[12];
                const float dy=state.body[13]-player.body[13];
                const float dz=state.body[14]-player.body[14];
                const float distanceSquared=dx*dx+dy*dy+dz*dz;
                if(distanceSquared>nearbyRadius*nearbyRadius)return;
                LogInfo("World car: session=%u id=%u kind=%s index=%u model=%s distance=%.3f pos=%.6f,%.6f,%.6f forward=%.6f,%.6f,%.6f velocity=%.6f,%.6f,%.6f angular=%.6f,%.6f,%.6f speed=%.6f rpm=%.3f gear=%d airborne=%u loadedWheels=%u pursuing=%u",
                    s.worldTraceSession,sample,kind,index,ride.modelName.c_str(),std::sqrt(distanceSquared),
                    state.body[12],state.body[13],state.body[14],state.body[8],state.body[9],state.body[10],
                    state.velocity[0],state.velocity[1],state.velocity[2],
                    state.angularVelocity[0],state.angularVelocity[1],state.angularVelocity[2],
                    state.speed,state.rpm,state.gear,unsigned(state.airborne),state.loadedWheels,unsigned(pursuing));
            };
            traceCar("player",0,s.launch.ride,player,false);
            for(unsigned i=0;i<s.opponents.Count();++i)
                if(!s.opponents.Eliminated(i))traceCar("opponent",i,s.opponents.Ride(i),s.opponents.State(i),false);
            for(unsigned i=0;i<s.traffic.Count();++i)
                traceCar("traffic",i,s.traffic.Ride(i),s.traffic.State(i),false);
            for(unsigned i=0;i<s.police.Count();++i)
                traceCar("police",i,s.police.Ride(i),s.police.State(i),s.police.IsPursuing(i));
            for(unsigned i=0;i<s.field.size();++i) {
                const auto& body=s.field[i]->State().body;
                LogInfo("World body: session=%u id=%u fieldIndex=%u identity=%zx simplePhysics=%u pos=%.6f,%.6f,%.6f",
                    s.worldTraceSession,sample,i,std::size_t(s.field[i]->CollisionIdentity()),
                    unsigned(s.field[i]->SimplePhysicsActive()),body[12],body[13],body[14]);
            }
            LogInfo("World player: session=%u id=%u speedometer=%.6f nosInput=%u nosVisual=%u nosCharge=%.6f speedbreaker=%u speedbreakerLevel=%.6f timeRecovering=%u aiControlled=%u engineBlown=%u rawInput=%.6f,%.6f,%.6f,%.6f appliedInput=%.6f,%.6f,%.6f,%.6f shiftUp=%u shiftDown=%u reset=%u gamebreaker=%u lookBack=%u",
                s.worldTraceSession,sample,player.speedometer,unsigned(controls[Action::Nos].held),unsigned(s.player.VisualNitrousActive()),
                player.nitrousCharge,unsigned(s.speedbreaker.Active()),s.speedbreaker.Level(),unsigned(s.speedbreaker.RecoveringTime()),
                unsigned(s.player.PlayerAIControlled()),unsigned(s.player.EngineBlown()),
                controls.throttle,controls.brake,controls.steering,controls.handbrake,
                vehicleInput.throttle,vehicleInput.brake,vehicleInput.steering,vehicleInput.handbrake,
                unsigned(controls[Action::ShiftUp].pressed),unsigned(controls[Action::ShiftDown].pressed),
                unsigned(controls[Action::Reset].pressed),unsigned(controls[Action::Gamebreaker].pressed),unsigned(s.camera.LookingBack()));
            const auto& pursuit=s.police.Pursuit();
            LogInfo("World pursuit: session=%u id=%u enabled=%u active=%u phase=%u heat=%.6f duration=%.6f sinceSeen=%.6f meter=%.6f bust=%.6f cooldown=%.6f cooldownRemaining=%.6f bounty=%u infractions=%u damaged=%u destroyed=%u cost=%u",
                s.worldTraceSession,sample,unsigned(s.PoliceActive()),unsigned(s.police.PursuitActive()),unsigned(pursuit.phase),hud.pursuitHeat,
                pursuit.duration,pursuit.timeSinceSeen,pursuit.pursuitMeter,pursuit.bustProgress,
                pursuit.cooldownProgress,pursuit.cooldownRemaining,pursuit.bounty,pursuit.infractions,
                pursuit.copsDamaged,pursuit.copsDestroyed,pursuit.CostToState());
            const auto& eye=s.camera.Eye();
            const auto& view=s.camera.View();
            const auto& frame=s.camera.Frame();
            LogInfo("World camera: session=%u id=%u mode=%u startup=%u pursuitMoment=%u blend=%u eye=%.6f,%.6f,%.6f projectionScale=%.6f angle=%u focus=%.6f view=%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f",
                s.worldTraceSession,sample,s.camera.Mode(),unsigned(s.StartupCameraActive()),unsigned(s.pursuitMoment.Active()),unsigned(s.camera.PrimaryBlendActive()),
                eye[0],eye[1],eye[2],s.camera.ProjectionScale(),unsigned(frame.projectionAngle),float(frame.focusDistance),
                view[0],view[1],view[2],view[3],view[4],view[5],view[6],view[7],
                view[8],view[9],view[10],view[11],view[12],view[13],view[14],view[15]);
            const auto& vp=s.camera.ViewProjection();
            LogInfo("World projection: session=%u id=%u viewProjection=%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f",
                s.worldTraceSession,sample,vp[0],vp[1],vp[2],vp[3],vp[4],vp[5],vp[6],vp[7],
                vp[8],vp[9],vp[10],vp[11],vp[12],vp[13],vp[14],vp[15]);
            const auto sky=s.world.SkyPhase();
            const auto* sun=s.world.SunDirection();
            const auto* archive=s.world.Archive();
            LogInfo("World environment: session=%u id=%u loaded=%u tunnelStrict=%u skyPhase=%.6f skyTravel=%d sunDirection=%.6f,%.6f,%.6f sections=%u instances=%zu placements=%zu effects=%zu",
                s.worldTraceSession,sample,unsigned(s.world.Loaded()),unsigned(s.world.InTunnelStrict()),sky.phase,sky.travel,
                sun[0],sun[1],sun[2],archive->LoadedSections(),archive->Instances().size(),
                archive->PhysicsPlacements().size(),archive->WorldEffects().size());
            const auto& helicopter=s.police.Helicopter();
            if(helicopter.active)LogInfo("World helicopter: session=%u id=%u exiting=%u mode=%u command=%u pos=%.6f,%.6f,%.6f velocity=%.6f,%.6f,%.6f target=%.6f,%.6f,%.6f desiredSpeed=%.6f fuel=%.6f",
                s.worldTraceSession,sample,unsigned(helicopter.exiting),helicopter.mode,helicopter.command,
                helicopter.pose[12],helicopter.pose[13],helicopter.pose[14],
                helicopter.velocity[0],helicopter.velocity[1],helicopter.velocity[2],
                helicopter.destination[0],helicopter.destination[1],helicopter.destination[2],helicopter.desiredSpeed,helicopter.fuelRemaining);
        }
        s.sirens.Update(milliseconds/1000.0f,s.police,player,s.camera);
        if(s.helicopterAudio){
            const auto&heli=s.police.Helicopter();
            auto placed=s.sirens.HelicopterPosition(heli.pose.data()+12,heli.velocity.data(),milliseconds/1000.0f);
            if(!s.helicopterAudio->Update(heli.active,heli.pose.data(),heli.velocity.data(),player.body.data()+12,placed,error))return false;
        }
        // ModeGate4E7470 admits the music moment only for a live SoundAI
        // phase0/1 and positive interactive-music gain. Both variants use the
        // existing ranked moment stream; off preserves a competing moment.
        // Tunnel4C5C00 follows the car in audio/scenery XYZ, independently of
        // camera rain shelter and its different set of eligible zone kinds.
        const float soundPosition[]{player.body[14],-player.body[12],player.body[13]};
        if(!s.momentAudio.MixParameters().PublishTunnelZones(
            s.world.Archive()->TrackPathZones(),soundPosition,error))return false;
        // Common pulses remain live until both player and moment consumers
        // have advanced; EndCommonUpdate clears them only in moment.Update.
        if(s.drag)vehicleInput=s.dragInput.Record();
        if(!s.engineAudio.Update(milliseconds/1000.f,player,vehicleInput,s.PlayerSoundFrame(),error) ||
           !s.cameraAudio.Pump(s.engineAudio.CommonCameraLevel(),error))return false;
        if(!s.momentAudio.Update(milliseconds/1000.0f,player.body.data()+12,false,s.sirens,error))return false;
        if(s.RaceOver()&&!s.scriptedExit) {
            NativeRaceCompletion completion;
            completion.mode=s.launch.mode;completion.event=s.launch.event;
            completion.position=hud.position;completion.elapsedSeconds=s.elapsed;
            completion.timeExpired=s.tollbooth && s.tollbooth->Expired();
            completion.vehicleFailed=s.drag && (s.dragTotalled || s.player.EngineBlown());
            if(s.finalPursuit){completion.position=1;completion.epicEndingComplete=s.finalPursuit->Won();}
            if(s.OrdinaryRaceStatistics()){
                std::array<RacerInfo*,16> order{};const unsigned count=s.opponents.Count()+1;
                if(s.trace)LogInfo("Race finalize timing: elapsed=%.6f courseLength=%.6f",
                    s.elapsed,s.route.Length());
                for(unsigned i=0;i<count;++i){
                    const unsigned failure=s.drag?(s.resultVehicles[i]->EngineBlown()?2u:
                        (i==0?s.dragTotalled:s.resultVehicles[i]->DragsterTotalled())?1u:0u):0u;
                    const float measuredElapsed=s.Measurements(i).Record().raceTimer.accumulated;
                    s.Measurements(i).Finalize(s.launch.event.type,s.route.Laps(),failure);
                    order[i]=&s.Measurements(i).Record();
                    if(s.trace){
                        const auto& measured=*order[i];
                        const auto& progress=i?s.opponents.Progress(i-1):s.progress;
                        const auto& model=i?s.opponents.Ride(i-1).modelName:s.launch.ride.modelName;
                        const auto& state=s.resultVehicles[i]->State();
                        LogInfo("Race finalize: racer=%u car=%s speed=%.6f topSpeed=%.6f physicalDistance=%.6f distance=%.6f percent=%.9g elapsed=%.6f projected=%.6f failure=%u cutShort=%u",
                            i,model.c_str(),state.speed,measured.topSpeed,measured.distanceTravelled,
                            progress.distance,measured.distancePercent,measuredElapsed,
                            measured.finishStatisticsCutShort?0.f:measured.raceTimer.accumulated,
                            failure,unsigned(measured.finishStatisticsCutShort));
                    }
                }
                const RacerStandingsQueries queries{nullptr,[](void*,RacerInfo* row){return float(row->raceTimer.Elapsed());}};
                // SortStandings5FDE80 compares the finalized class/finish flags
                // through Precedes5E31D0 before publishing every racer's place.
                for(unsigned outer=count-1;outer>0;--outer)for(unsigned inner=0;inner<outer;++inner)
                    if(order[inner]->Precedes(order[outer],queries))std::swap(order[inner],order[outer]);
                for(unsigned i=0;i<count;++i)order[i]->position=int(i+1);
                completion.position=unsigned(s.statistics.Record().position);
            }
            if(s.pursuitChallenge){
                completion.position=s.pursuitChallenge->Won()?1:2;
                completion.timeExpired=s.pursuitChallenge->Expired();
                completion.challengePursuit=s.police.Pursuit();
            }
            if(s.speedtrap)completion.speedtrapScore=s.speedtrap->Score(0);
            s.statistics.Publish(completion);
            completion.routeLength=s.route.Length();completion.initialRating=s.launch.adaptiveDifficulty;
            std::vector<RaceResult> results;
            for(const auto& entrant:entrants) {
                const auto& progress=entrant.player?s.progress:s.opponents.Progress(entrant.opponentIndex);
                float time=entrant.player?s.elapsed:s.finishTimes[entrant.opponentIndex];
                const unsigned index=entrant.player?0:entrant.opponentIndex+1;
                bool finished=s.knockout?s.knockout->Finished(index):progress.finished;
                if(s.pursuitChallenge)finished=s.pursuitChallenge->Won();
                if(s.finalPursuit)finished=s.finalPursuit->Won();
                const bool eliminated=s.knockout && s.knockout->Eliminated(index);
                // PostRace::Enter -> FinalizeRaceStats6021B0 finalizes the
                // offline sprint/circuit timers before showing the standings.
                if(!finished && !s.knockout && !s.tollbooth && !s.pursuitChallenge && !(entrant.player && completion.vehicleFailed)) {
                    time=ProjectedRaceTime(s.elapsed,entrant.progressPercent);
                    finished=true;
                }
                const unsigned position=s.pursuitChallenge?completion.position:s.OrdinaryRaceStatistics()?
                    unsigned(s.Measurements(index).Record().position):entrant.position;
                results.push_back({position,entrant.name,time,finished,entrant.speedtrapScore});
                if(s.OrdinaryRaceStatistics()){
                    auto& measured=s.Measurements(index);
                    auto& row=results.back();const auto& record=measured.Record();
                    row.racer=index;row.player=entrant.player;row.retired=eliminated;row.completedLaps=unsigned(record.lapIndex);
                    row.statusHash=record.stopFlags[2]?0x01e66364u:record.stopFlags[1]?0xb7b75185u:
                        record.stopFlags[0]?0x5d82dba2u:0;
                    row.topSpeed=record.topSpeed;row.averageSpeed=record.AverageSpeed();
                    row.speedAwardTime=record.speedAwardTime;row.distanceAwardTime=record.distanceAwardTime;
                    row.perfectShifts=record.unk_114_words[0];row.trafficCollisions=record.unk_114_words[1];
                    std::copy(std::begin(record.progressTimes),std::end(record.progressTimes),row.splits.begin());
                    std::copy(std::begin(record.progressPositions),std::end(record.progressPositions),row.splitPositions.begin());
                    row.laps.assign(measured.Laps().begin(),measured.Laps().end());
                    row.elapsedSeconds=record.raceTimer.accumulated;row.finished=record.finished!=0;
                    finished=row.finished;
                }
                if(s.speedtrap){
                    results.back().speedtrapRacer=index;
                    results.back().speedtrapMetresPerSecond=s.speedtrap->RecordedSpeeds(index);
                    results.back().speedtrapRanks=s.speedtrap->RecordedRanks(index);
                }
                completion.racers.push_back({position,progress.fraction*100,entrant.player,finished,eliminated,entrant.speedtrapScore});
            }
            if(s.finalPursuit){
                if(!s.finalPursuit->Won()){error="epic result precedes the physical escape NIS";return false;}
                if(!s.screens.ShowPursuitRewards(*s.packages,*s.text,s.police.Pursuit(),{},{},error,nullptr,true))return false;
            }else if(s.pursuitChallenge) {
                if(s.pursuitChallenge->Won()) {
                    const auto& goal=*s.pursuitChallenge;
                    const auto& attributes=s.route.Attributes();
                    const auto* event=attributes.image.Find(0x5cea9d46u,s.launch.event.collectionKey);
                    const NativePursuitChallengeReward reward{goal.Name(),goal.Ordinal(),
                        event?attributes.Number(*event,0x477ec5aau):0u,goal.Target(),goal.Value()};
                    if(!s.screens.ShowPursuitRewards(*s.packages,*s.text,s.police.Pursuit(),{},{},error,&reward))return false;
                }else s.screens.Busted(false,true);
            }
            else if(s.tollbooth && completion.timeExpired && s.launch.mode==NativeDriveMode::CareerRace)
                // The failed career Tollbooth raises EPause623A90's restricted
                // restart menu, retaining its ordinary confirmation callbacks.
                s.screens.Busted(s.CanAbandonToFreeRoam(),false);
            else if(s.tollbooth)s.screens.FinishTollbooth(s.tollbooth->ResultTimes(s.progress.finished,s.elapsed),
                completion.timeExpired,completion.topSpeed,float(completion.averageSpeed),completion.trafficCollisions);
            else s.screens.Finish(results,completion.timeExpired,bool(s.speedtrap),completion.vehicleFailed?
                (s.player.EngineBlown()?0x7449d26du:0x4ba0d22fu):0,s.OrdinaryRaceStatistics()?s.launch.event.type:~0u,s.route.Laps());
            const bool challengeSprint=s.launch.mode==NativeDriveMode::ChallengeSeries && s.launch.event.awardsChallengeParts;
            const bool offlineRace=s.launch.mode==NativeDriveMode::QuickRace ||
                s.launch.mode==NativeDriveMode::CareerRace || s.launch.mode==NativeDriveMode::ChallengeSeries;
            if(offlineRace && s.launch.event.group!=16 &&
               !s.finalPursuit && !s.pursuitChallenge && completion.position==1 &&
               !completion.timeExpired && !completion.vehicleFailed) {
                // ShowIncoming60AC20 selects InGamePhotoMaster for an offline
                // win; the authored no-screen prologue has its own exit owner.
                const auto& attributes=s.route.Attributes();
                const auto* event=attributes.image.Find(0x5cea9d46u,s.launch.event.collectionKey);
                if(!event){error="photo finish has no event attributes";return false;}
                const bool rival=s.launch.mode==NativeDriveMode::CareerRace && attributes.Flag(*event,0xff5ee5d6u);
                s.finishCameraName=attributes.Text(*event,0x62dfc259u);
                const std::string image=rival?"PHOTOFINISH_RIVAL":attributes.Text(*event,0x038a3b53u);
                if(image.empty()){error="photo finish has no authored texture";return false;}
                const unsigned textureKey=NativePackageRegistry::NameHash(image);
                // PhotoFinishScreen58E630 streams only the selected entry.
                if((!s.textures->Find(textureKey) && !s.textures->Load(
                        s.root/"GLOBAL/HUDTEXTURESPHOTOFINISH.BIN",error,textureKey)) ||
                   !s.textures->EnsureImage(window.Device(),textureKey,error))return false;
                const float cash=std::bit_cast<float>(attributes.Number(*event,0xd8baa07bu));
                s.challengePartsNoticePending=challengeSprint;
                s.engineAudio.ChannelFlag(true,15); // PhotoFinishScreen::Initialize, CinemSlow
                s.screens.ShowCareerFinish(textureKey,rival,s.elapsed,
                    s.tollbooth?s.tollbooth->Remaining(s.elapsed):0.f,s.statistics.Record().finishSpeed,
                    cash,bool(s.speedtrap),completion.speedtrapScore,
                    s.launch.mode==NativeDriveMode::CareerRace?2u:0u);
            }
            s.completion=std::move(completion);
            LogInfo("Native race finished: elapsed=%.3f position=%u racers=%u distance=%.3f",
                    s.elapsed,s.completion->position,hud.racers,s.progress.distance);
        }
    }
    const bool photoSummaryWasVisible=s.screens.PhotoFinishSummaryVisible();
    s.screens.Advance(milliseconds);
    if(!photoSummaryWasVisible && s.screens.PhotoFinishSummaryVisible()){
        // FinishCinematic posts MMiscSound(2) before changing channel flags.
        // SFX_Common4EBD90 publishes Common2; EAX CommonSound ignores kind2.
        s.momentAudio.MixParameters().MiscSound(2);
        s.cameraAudio.Request(s.engineAudio.CommonCameraLevel());
        // FinishCinematic replaces CinemSlow with the PhotoFinish mix.
        s.engineAudio.ChannelFlag(false,15);
        s.engineAudio.ChannelFlag(true,1);
    }
    if(s.challengePartsNoticePending && s.screens.PhotoFinishSummaryVisible()) {
        if(!s.screens.OpenChallengePartsNotice(*s.packages,error))return false;
        s.challengePartsNoticePending=false;
        s.challengePartsAward=true;
    }
    if(s.screens.PhotoFinishCameraRequested()&&!s.finishCameraName.empty()) {
        // PhotoFinishScreen::BeginCinematic posts the named 621120 request
        // using GetPhotoFinishCamera (5FCC00) and the frozen player's frame.
        if(!s.finishCamera) {
            nis::NativeActivityScenePlacement placement;
            const auto body=s.player.CinematicAnchorFrame();
            math::PermuteMatrixAxes(placement.followedCar.data(),body.data());
            placement.followedCar[12]=body[14];
            placement.followedCar[13]=-body[12];
            placement.followedCar[14]=body[13];
            placement.origin=placement.followedCar;
            placement.collision=s.world.Scene();
            if(s.worldTrace)placement.unplacedViewTrace=&s.unplacedFinishView;
            s.finishCamera.emplace();
            if(!s.finishCamera->LoadNamedCameraPlayback(s.root,"Cinematics",s.finishCameraName,placement,error)||
               !s.finishCamera->StartNamedCameraPlayback(error,true))return false;
        }
        // FinishCinematic leaves wall-time playback when the summary opens.
        // Retain the last presented photo view while simulation stays paused.
        if(s.screens.PhotoFinishCameraAdvancing()&&!s.finishCamera->Finished()) {
            const float seconds=milliseconds/1000.f;
            if(!s.finishCamera->Advance(seconds,error))return false;
            s.camera.PublishSceneCamera(s.finishCamera->Frame()->camera,seconds,window.Width(),window.Height());
            if(s.worldTrace) {
                const auto& frame=*s.finishCamera->Frame();
                const auto& pose=frame.camera;
                TraceFinishMatrix(s.worldTraceSession,s.worldTraceFrame,"iceBeforePlacement",s.unplacedFinishView.data());
                TraceFinishMatrix(s.worldTraceSession,s.worldTraceFrame,"iceAfterPlacement",pose.authoredView.data());
                TraceFinishMatrix(s.worldTraceSession,s.worldTraceFrame,"body",s.player.State().body.data());
                TraceFinishMatrix(s.worldTraceSession,s.worldTraceFrame,"view",s.camera.View().data());
                TraceFinishMatrix(s.worldTraceSession,s.worldTraceFrame,"viewProjection",s.camera.ViewProjection().data());
                LogInfo("World finishCamera: session=%u frame=%u mono=%.6f track=%s sceneTime=%.6f cut=%u eye=%.6f,%.6f,%.6f look=%.6f,%.6f,%.6f angle=%u roll=%.6f",
                    s.worldTraceSession,s.worldTraceFrame,WorldTraceMonotonicSeconds(),s.finishCameraName.c_str(),
                    frame.sceneTime,pose.cut,pose.eye[0],pose.eye[1],pose.eye[2],
                    pose.look[0],pose.look[1],pose.look[2],unsigned(pose.fieldOfView),pose.roll);
            }
        }
    }
    if(!s.PollHudResources(window,error))return false;
    s.screens.SetViewport(window.Width(),window.Height());
    s.safehouseZones.Update(s.player,s.scheduler.step,s.SafehouseEligible()&&!s.screens.Paused()&&!s.screens.ResultsActive(),s.launch.careerBin);
    s.screens.SetSafehouseInvitation(s.safehouseZones.Contact()!=nullptr);
    const auto mapPhase=s.police.Pursuit().phase;
    const bool mapPursuit=mapPhase==ai::NativePursuitPhase::Pursuit ||
        mapPhase==ai::NativePursuitPhase::Cooldown || mapPhase==ai::NativePursuitPhase::Busted;
    s.screens.SetMinimapGameplayState(!s.FreeRoam(),mapPursuit,
        mapPhase==ai::NativePursuitPhase::Cooldown,bool(s.startupScene)||bool(s.arrestScene)||s.pursuitMoment.Active()||s.camera.PursuitCameraHudHidden());
    const auto& mapPose=s.player.State();
    if(s.HudReady()&&!s.drag && !s.screens.UpdateMinimap(mapPose.body.data()+12,mapPose.body.data()+8,mapPose.speed,
            !s.FreeRoam(),s.screens.Settings().gameplay[s.FreeRoam()?4:5],error))return false;
    if(s.finalPursuit)s.screens.SetMinimapScriptedCheckpoint(s.finalPursuit->Destination().position.data(),s.finalDestination);
    for(unsigned i=0;i<s.opponents.Count();++i) {
        if(s.opponents.Eliminated(i)){
            if(auto* hud=s.screens.HudPackage())
                if(auto* icon=hud->FindHash(NativePackageRegistry::NameHash(("MMICON_AIRACER_"+std::to_string(i)).c_str())))
                    icon->flags|=0x02400001u;
            continue;
        }
        const auto& car=s.opponents.State(i).body;
        s.screens.SetMinimapOpponent(i,car.data()+12,car.data()+8);
    }
    if(s.PoliceActive()){
        for(unsigned i=0;i<8;++i){
            if(i<s.police.Count() && s.police.IsPursuing(i)){
                const auto& body=s.police.State(i).body;
                s.screens.SetMinimapPolice(i,body.data()+12,body.data()+8);
            }else s.screens.SetMinimapPolice(i,nullptr,nullptr);
        }
    }
    if(s.safehouseDrive && s.showSafehouseOnMap)
        s.screens.SetMinimapSafehouse(s.safehouseDrive->MapItem().position.data());
    if(!window.ApplyPendingVideoSettings()){error="cannot apply race video settings";return false;}
    if(!s.xboxTreatment.Prepare(window,s.root,*s.textures,error,s.world.TakeFirstViewAfterLoad()))return false;
    if(!s.sunFlare.Prepare(window,s.root,*s.textures,error))return false;
    {
        platform::perf::ScopeStage trackStage(platform::perf::Stage::Track);
        if(!s.world.SetSafehouseMarkers(OrdinarySafehouses(),OrdinarySafehouseMarkersVisible(),s.launch.careerBin,error)||
           !s.world.PrepareView(window,s.camera.Eye().data(),error))return false;
    }
    if(worldSeconds>0)s.world.UpdateSkidMarks(s.field);
    const bool cinematic=s.StartupCameraActive()||s.pursuitMoment.Active()||s.finishCamera.has_value()||s.camera.PursuitCameraHudHidden();
    const bool allowMotionBlur=s.finishCamera?s.finishCamera->MotionBlurAllowed():
        s.StartupCameraActive()?s.finalStart->MotionBlurAllowed():
        !s.pursuitMoment.Active()||s.pursuitMoment.MotionBlurAllowed();
    // FEngHud::CanShowFeatures requires the primary mover to have kind 1.
    // The named ICE camera owns kind 14 until the director's completion.
    const bool hudVisible=s.screens.HudVisible()&&!cinematic&&!s.police.AuthoredPursuitPending();
    // FEngHud::RunUpdate selects features before its expanded-mode publication.
    // BeginRace numeric binding must not consume this first runtime update.
    s.screens.SelectHudFeatures(s.HudReady() && hudVisible &&
        !scriptedPostRace && !s.camera.LookingBack());
    // FEngHud58CA30 selects/remasks features before dispatching Countdown5679B0.
    // The widget owns the presented-frame phase after simulation tasks.
    if(s.screens.HudFeaturesActive() && !s.OpenWorld() && !s.intro.rollingStart &&
       !s.gridStartup.Waiting()) {
        s.countdown.Advance(copy::publishedWorldClockTicks);
        if(s.countdown.TakeStarted()) {
            s.engineAudio.ChannelFlag(false,8);
            s.started=true;
            // MCountdownDone -> Lua SetStaging60DF70 releases this same roster
            // before the following simulation task, without another body step.
            for(auto* vehicle:s.resultVehicles)if(vehicle)vehicle->SetStaging(false);
        }
        for(const auto cue:s.countdown.PendingCues())
            if(cue==RaceCountdownCue::ThreeTwoOne&&!s.countdownAudio.Start(error))return false;
        s.countdown.ClearCues();
    }
    if(!window.Begin()) {error="cannot begin race frame";return false;}
    // PreDisplay504C50 / PlotAnchorMarks503830 precede AdvanceSkyPhase769360.
    s.sunFlare.PlotEnvironmentMarks(s.camera.Frame(),*s.world.VehicleLighting().sky);
    s.shadowCars.clear();
    s.shadowCars.push_back({&s.playerRenderer,&s.player});
    for(unsigned i=0;i<s.opponents.Count();++i)
        if(!s.opponents.Eliminated(i))s.shadowCars.push_back({s.opponentRenderers[i].get(),s.field[s.shadowCars.size()]});
    for(unsigned i=0;i<s.traffic.Count()+s.police.Count();++i){
        const auto& ride=i<s.traffic.Count()?s.traffic.Ride(i):s.police.Ride(i-s.traffic.Count());
        unsigned lights=0;float blinkOffset=0;
        if(i>=s.traffic.Count()) {
            const unsigned index=i-s.traffic.Count();
            const auto& body=s.police.State(index);
            auto [phase,created]=s.policeLightPhases.try_emplace(&body,0);
            // One CarRenderInfo+10C random phase shared by main/cube views.
            if(created)phase->second=float(math::RandomScaled(1.f));
            blinkOffset=phase->second;
            if(s.police.IsPursuing(index))lights=0x7000u;
        }
        s.shadowCars.push_back({s.trafficRenderers.at(ride.physicsKey).get(),
            s.field[s.shadowCars.size()],lights,blinkOffset});
    }
    if(s.police.Helicopter().active){
        const auto&heli=s.police.Helicopter();
        s.shadowCars.push_back({nullptr,nullptr,0,0,&s.helicopterRenderer,&heli.pose,&heli.modelPivot});
    }
    if(!s.world.UpdateVehicleEmitters(s.shadowCars,s.camera.Eye().data(),
        s.StartupCameraActive()||s.pursuitMoment.Active()||s.finishCamera.has_value(),s.camera.View().data(),error))return false;
    // AdvanceSkyPhase769360 reads PrepareFrameTime661280 elapsed seconds.
    s.world.AdvanceEnvironment(time::NativeFrameElapsedSeconds(),worldSeconds,
        !s.screens.Paused()&&!s.screens.ResultsActive()&&!scriptedPostRace);
    bool ok=s.world.RenderEnvironment(window,s.camera.Frame(),s.player.State().body.data()+12,s.shadowCars,error,&s.sunFlare,s.rearViewLayout.RequestedCameraMode());
    // OutsidePov46AFA0 -> UpdateCameraMode6CFA10 selects layout2 only for
    // bumper/hood. SingleRaceHudWanted595D40 also requires runtime option39
    // and the live HUD_SingleRace.fng page; HUD_Drag alone never enables it.
    const auto* rearHud=s.screens.HudPackage();
    const bool mirrorWanted=!previousHudFeatures && s.camera.Mode()<2 && !s.camera.LookingBack() &&
        s.screens.Settings().gameplay[3]!=0 && rearHud &&
        rearHud->Hash()==NativePackageRegistry::NameHash("HUD_SingleRace.fng") &&
        hudVisible && !scriptedPostRace;
    const auto mirrorProfile=ConfiguredGraphicsProfile();
    s.rearViewLayout.Select(mirrorWanted);
    const bool rearView=mirrorProfile!=GraphicsProfile::Xbox360 && s.rearViewLayout.SurfaceEnabled();
    const bool cubeView=mirrorProfile==GraphicsProfile::Xbox360 && s.rearViewLayout.CubeEnabled();
    if(ok && rearView) {
        const auto anchor=s.player.CameraAnchorFrame();
        ok=s.world.RenderRearView(window,s.camera.Frame(),anchor.data(),
            std::span<const render::DrivingShadowCaster>(s.shadowCars).subspan(1),error);
    }
    if(ok && platform::render::Clear(window.Device(),0,nullptr,2,0,1,0)<0){ok=false;error="cannot clear race depth";}
    if(ok)ok=s.world.Render(window,s.camera.View().data(),s.camera.ViewProjection().data(),s.camera.Eye().data(),s.camera.ProjectionScale(),error);
    if(ok && s.camera.RenderCar()) ok=DrawCar(s.playerRenderer,window,s.player,s.camera,error);
    for(unsigned i=0,fieldIndex=1;ok && i<s.opponents.Count();++i)
        if(!s.opponents.Eliminated(i)){
            ok=DrawCar(*s.opponentRenderers[i],window,*s.field[fieldIndex],s.camera,error);
            if(ok)s.world.ObserveSkidRender(*s.field[fieldIndex],s.camera.Eye().data());
            ++fieldIndex;
        }
    std::erase_if(s.policeLightPhases,[&](const auto& entry){
        for(unsigned i=0;i<s.police.Count();++i)if(entry.first==&s.police.State(i))return false;
        return true;
    });
    for(unsigned i=0;ok && i<s.traffic.Count()+s.police.Count();++i){
        const bool civilian=i<s.traffic.Count();
        const unsigned index=civilian?i:i-s.traffic.Count();
        const auto& body=civilian?s.traffic.State(index):s.police.State(index);
        const auto& extent=s.field[1+s.ActiveOpponents()+i]->HalfExtents();
        const bool visible=VehicleInView(body.body,extent,s.camera.ViewProjection());
        if(civilian)s.traffic.ObserveVisibility(index,visible);
        else s.police.ObserveVisibility(index,visible);
        const auto& ride=civilian?s.traffic.Ride(index):s.police.Ride(index);
        // StartPursuit42AB80 enables7000; EndPursuit409820 clears it.
        const unsigned policeLights=!civilian&&s.police.IsPursuing(index)?0x7000u:0u;
        if(visible){
            ok=DrawCar(*s.trafficRenderers.at(ride.physicsKey),window,*s.field[1+s.ActiveOpponents()+i],s.camera,error,policeLights);
            if(ok)s.world.ObserveSkidRender(*s.field[1+s.ActiveOpponents()+i],s.camera.Eye().data());
        }
    }
    if(ok&&s.police.Helicopter().active){
        const auto&heli=s.police.Helicopter();
        ok=s.helicopterRenderer.Render(window,heli.pose,s.camera.View().data(),s.camera.ViewProjection().data(),s.camera.Eye().data(),error,heli.modelPivot);
    }
    // Stock6DBB20 precedes flares and every scene effect, independently of VT.
    if(ok)ok=s.treatment.RenderMotion(window,s.root,s.camera.Frame(),
        allowMotionBlur,
        platform::ReadNativeDepthOfFieldDetail(),error);
    if(ok) {
        //744E20 walks every live vehicle; flare visibility does not gate the
        // three-pose history. Model renderers may be shared by traffic actors.
        for(const auto& actor:s.shadowCars){
            if(!ok)break;
            if(!actor.renderer||!actor.vehicle)continue;
            if(actor.vehicle==&s.player&&!s.camera.RenderCar())continue;
            ok=actor.renderer->RenderFlares(window,*actor.vehicle,s.camera.View().data(),
                s.camera.ViewProjection().data(),s.camera.Eye().data(),error,
                s.camera.ProjectionScale(),actor.lightFlags,actor.blinkOffset);
        }
    }
    if(ok)ok=s.world.RenderEffects(window,s.camera.View().data(),s.camera.ViewProjection().data(),error);
    if(ok)ok=s.world.RenderRain(window,s.camera.Frame(),s.player.State().body.data(),
        s.camera.ViewProjection().data(),worldSeconds,s.screens.Paused(),error);
    if(ok)s.police.ObserveView(s.camera.Eye().data(),&s.camera.Frame(),s.world.InTunnelStrict());
    // SceneRenderer6DFxxx draws the sun after particles/flares and before VT.
    if(ok)ok=s.sunFlare.Render(window,s.camera.Frame(),s.camera.ViewProjection().data(),
        *s.world.VehicleLighting().sky,error);
    // ComposeFrame within 6DE300 resolves lens rain before colour grading and VT.
    // Its refraction samples the untreated scene; the completed drops must
    // pass through the same PC bloom/vignette/tone mapping as the road.
    if(ok)ok=s.world.RenderRainLens(window,error);
    if(ok) {
        publishTreatmentSubject();
        if(ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360) {
            const auto& camera=s.camera.Frame();
            // Named startup/moment ICE publishes its actual view into this frame;
            // the stored gameplay POV is not the active mover during it.
            const auto pov=s.camera.Mode();
            const render::NativeXboxMotionView motion{camera,allowMotionBlur,
                cinematic?14u:1u,!cinematic&&pov>=2&&pov<=6,!cinematic&&s.camera.PrimaryBlendActive()};
            ok=s.xboxTreatment.Render(window,false,error,motion,cinematic);
        } else ok=s.treatment.Render(window,s.root,*s.textures,false,error,false,!cinematic&&s.camera.PrimaryBlendActive());
    }
    if(ok && rearView)ok=s.world.DrawRearView(window,error);
    if(ok && cubeView)ok=s.world.DrawXboxRearView(window,error);
    // FEngHud feature selection excludes the game-flow-6 modal stack. The
    // authored InGameBackground layer precedes Pause_Main and its pushed dialog.
    if(auto* hud=s.screens.HudPackage();ok && hud && hudVisible && s.screens.HudFeaturesActive())
        ok=s.hud.Render(window,*hud,*s.textures,*s.text,nullptr,false,s.screens.MinimapTextures(),
            ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360,&s.hudResources.Textures());
    if(auto* background=s.screens.BackgroundPackage();ok && background)
        ok=s.modalBackground.Render(window,*background,*s.textures,*s.text);
    if(auto* pause=s.screens.PauseUnderDialogPackage();ok && pause)
        ok=s.pauseUnderDialog.Render(window,*pause,*s.textures,*s.text);
    if(auto* overlay=s.screens.OverlayPackage();ok && overlay) ok=s.overlay.Render(window,*overlay,*s.textures,*s.text);
    if(ok && overlayPackage) {
        // SummonChyron (595ED0) pushes EA_Trax onto the driving HUD.
        const bool hudScale=ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360 &&
            overlayPackage->Hash()==NativePackageRegistry::NameHash("EA_Trax.fng");
        ok=s.globalLayer.Render(window,*overlayPackage,*s.textures,*s.text,nullptr,false,nullptr,hudScale);
    }
    if(ok)ok=s.RenderWorldFade(window,milliseconds,error);
    platform::perf::ScopeStage presentStage(platform::perf::Stage::Present);
    const bool presented=window.End();
    presentStage.Finish();
    if(presented) {
        // GameFrame::Animate/Finish publishes one world stamp after all
        // simulation substeps, including the prerace acquisition branch.
        sim::WorldClock::PublishAnimation(worldSeconds);
        sim::WorldClock::Advance();
    }
    if(ok && presented && s.finishCamera) {
        if(const auto* frame=s.finishCamera->Frame())
            if(!s.finishCamera->Presented(frame->serial,error))return false;
    }
    if(ok && presented && s.StartupCameraActive()) {
        if(!s.finalStart->Presented(error))return false;
    }
    if(ok && presented && s.pursuitMoment.Active()) {
        if(!s.pursuitMoment.Presented(s.player,error))return false;
        if(!s.pursuitMoment.Active())s.camera.Reset();
    }
    if((!ok || !presented) && error.empty()) error="cannot present race frame";
    return ok && presented;
}
}

namespace nfs::race::native {
bool NativeRaceSession::PumpPerformanceTuning(std::span<const std::uint8_t> profile,std::vector<std::uint8_t>&updated,std::string&error){
    updated.clear();if(!state_)return true;
    auto& s=*state_;const auto result=s.screens.TakePerformanceTuningResult();
    if(!result||!result->save)return true;
    if(!frontend::native::WriteNativePerformanceSettings(profile,result->settings,updated,error))return false;
    s.performanceTuning=result->settings;s.performanceTuningLoaded=true;
    // CustomTuningScreen576170 posts the selected row to PVehicle6693D0;
    // update its existing simulation interfaces without resetting the body.
    s.player.SetTunings(s.performanceTuning.presets[s.performanceTuning.preset]);
    return true;
}
}
