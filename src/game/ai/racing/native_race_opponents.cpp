#include "game/ai/racing/native_perp_task_phase.h"
#include "game/ai/racing/native_race_action_clock.h"
#include "game/frontend/garage/native_initial_car_database.h"
#include "game/frontend/garage/native_car_performance.h"
#include "game/ai/racing/native_race_opponents.h"
#include "game/ai/racing/native_race_catch_up.h"
#include "game/ai/racing/native_race_driver.h"
#include "game/ai/racing/native_race_navigation.h"
#include "game/ai/racing/native_race_avoidables.h"
#include "game/ai/racing/native_race_performance.h"
#include "game/ai/vehicles/simple_vehicle_physics.h"
#include "game/math/sampling/sample_table.h"
#include "game/math/scalar/interval.h"
#include "game/attrib/images/native_attribute_access.h"
#include "game/attrib/images/native_driving_attributes.h"
#include "core/hash.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>

namespace nfs::ai {
namespace {
car::DrivingPose Pose(const race::native::NativeRacePose& source) {
    car::DrivingPose result;
    std::copy(source.position.begin(),source.position.end(),result.transform.begin()+12);
    const float length=std::sqrt(source.forward[0]*source.forward[0]+source.forward[2]*source.forward[2]);
    const float x=source.forward[0]/length,z=source.forward[2]/length;
    result.transform[0]=z;result.transform[2]=-x;
    result.transform[8]=x;result.transform[10]=z;
    return result;
}
unsigned Word(std::span<const std::uint8_t> value,unsigned offset=0) {
    unsigned result=0;if(value.size()>=offset+4)std::memcpy(&result,value.data()+offset,4);return result;
}
}
struct NativeRaceOpponents::Impl {
    struct Opponent {
        unsigned characterKey=0;
        frontend::native::NativePlayerCarRide ride;
        car::DrivingPose spawn;
        car::NativeDrivingVehicle vehicle;
        NativeRaceCatchUpHistory catchUp;
        NativeRaceDriver driver;
        NativeRaceDriverTuning tuning{};
        NativeRacePerformance performance;
        float accelerationStrength=0;
        race::native::NativeRaceProgress progress;
        world::WRoadNav navigator{};
        world::RoadNavigationBindings movement{};
        world::InlineCookieTrail trail{};
        unsigned currentLeg=0;
        std::array<float,3> lastPathTarget{};
        bool pathRequested=false;
        bool eliminated=false;
        bool navigationReady=false;
        bool detailedStepPrepared=false;
        bool actionStarted=false;
        float offPathTaskProgress=-1.f;
        float actionTaskProgress=0;
        car::DrivingControls controls{};
        std::vector<const void*> avoidableOverlaps;
        std::array<world::NavCookie,33> visibilityScratch{};
    };
    struct SimpleQueries final:SimpleVehiclePhysicsQueries {
        Opponent& entry;
        explicit SimpleQueries(Opponent& value):entry(value){}
        int PhysicsMode() override {return 2;}
        math::Calculation SpeedFactor() override {return entry.catchUp.Factor(entry.tuning.skill);}
        math::Calculation Acceleration(unsigned speed) override {
            return entry.performance.Acceleration(std::bit_cast<float>(speed));
        }
        math::Calculation SpeedLimitScale() override {return entry.performance.MaximumSpeed();}
        bool Reversing() override {return entry.vehicle.IsReversing();}
        // The original state slot C4 is PVehicle::IsOffWorld, also used by
        // ShouldDoSimplePhysics4097C0. This adapter is selected only off-world.
        bool Airborne() override {return true;}
        bool SurfaceHeight(float& height) override {
            if(!entry.navigator.trailEnabled)return false;
            // WRoadNav+40 is the current cookie's Y (+C + 13 DWORDs).
            height=std::bit_cast<float>(entry.navigator.currentCookie.words[13]);
            return true;
        }
        bool HasCornerHeights() override {return true;}
        math::Calculation CornerHeight(unsigned corner) override {
            return entry.vehicle.SuspensionRideHeight(corner);
        }
    };
    race::native::NativeRaceRoute* route=nullptr;
    bool drag=false,avoidanceDirty=true;
    float avoidanceTaskProgress=0;
    race_avoidance::OverlapLists avoidanceOverlaps;
    std::vector<NativeRaceAvoidableVehicle> avoidanceVehicles;
    std::vector<race_avoidance::Participant> avoidancePopulation;
    NativeRaceCatchUp catchUp;
    std::array<float,3> playerPerformanceValues{};
    bool playerPerformanceValid=false;
    car::DrivingPose playerSpawn;
    // The disabled human racecar still constructs its ordinary AIPerp task.
    float playerActionTaskPhase=0;
    std::vector<std::unique_ptr<Opponent>> entries;
    NativeRacePerformance playerPerformance;
    unsigned playerCarKey=0;
    bool InitializeNavigation(Opponent& entry,const car::DrivingPose& pose,bool drag,std::string& error,bool raceStarted=true) {
        // Live AI seeks from its current road placement. The policy-6 paths
        // measured between markers belong to race progress, not this driver.
        route->InitializeNavigator(entry.navigator,false);
        if(drag)entry.navigator.laneType=2;
        // ConfigureVehicleNavigation43A9A0 maps racer driverClass3 to policy2.
        // Policy6 belongs to checkpoint distance measurement, not live AI.
        world::WRoadNav::SetPathPolicy(&entry.navigator,2);
        // ConfigureVehicleNavigation43A9A0 retains Initialize's +54=0.
        // Live road placement must include the junction under this car.
        entry.navigator.field_54=0;
        // DetermineVehicleHalfWidth76F3D0 takes the real rigid-body X extent.
        // SetBoundPos uses it to keep the navigator clear of lane boundaries.
        entry.navigator.field_88=entry.vehicle.HalfExtents()[0];
        entry.movement=*entry.navigator.movementBindings;
        entry.movement.updateTrail=UpdateNativeRaceTrail;
        // SetRaceFilter404570 is enabled by the active race. Preserve that
        // gate in target placement and off-path probes as well as movement;
        // the general road-network bindings have no active race owner.
        entry.movement.shortcutEnabled=[](void*){return true;};
        entry.navigator.movementBindings=&entry.movement;
        entry.navigator.field_51=1;
        entry.trail.ring.count=0;entry.trail.ring.lastIndex=-1;entry.trail.ring.capacity=32;
        entry.navigator.cookieTrail=&entry.trail.ring;entry.navigator.trailEnabled=1;
        // ResetDriveToNavigation422610 receives mode2 from StartNavigator423010:
        // retain the car's lateral position, then snap to a selectable lane.
        if(!world::WRoadNav::InitializeAtPoint(&entry.navigator,pose.transform.data()+12,
                                               pose.transform.data()+8,0,1)) {
            error="authored opponent grid cannot be seated on a road segment";return false;
        }
        if(raceStarted)entry.navigator.SnapToSelectableLane();
        // RaceSession::StartNavigator seeds the ordinary race sixty metres
        // ahead (normal race's 0x42700000 packet, before its first AI frame).
        if(raceStarted)entry.navigator.Advance(0x42700000u,pose.transform.data()+8,0);
        UpdateNativeRaceRoadVisibility(entry.navigator,pose.transform.data()+12);
        if(!entry.progress.Update(*route,entry.vehicle.State().body.data()+12,error))return false;
        entry.navigationReady=true;
        return true;
    }
};
NativeRaceOpponents::NativeRaceOpponents():impl_(std::make_unique<Impl>()){}
NativeRaceOpponents::~NativeRaceOpponents()=default;

bool NativeRaceOpponents::Initialize(const std::filesystem::path& root,
    const race::native::NativeQuickRaceEvent& event,race::native::NativeRaceRoute& route,
    unsigned requested,const frontend::native::NativePlayerCarCatalog& catalog,std::string& error,
    unsigned difficulty,bool catchUp,float adaptiveDifficulty,bool careerMode,
    const frontend::native::NativePlayerCarRide* playerRide,std::span<const float> constructorPerformance) {
    if(requested>15) {error="opponent count exceeds original sixteen-racer grid";return false;}
    if(difficulty>2||!std::isfinite(adaptiveDifficulty)) {error="invalid race difficulty settings";return false;}
    auto next=std::make_unique<Impl>();next->route=&route;next->drag=event.type==2;
    std::vector<unsigned> characters(requested+1,0);
    // CustomRace::CreateRaceActivity 5FD370 preserves/repeats an authored
    // roster and uses its real stock character when that roster is empty.
    const auto& attributes=route.Attributes();
    const auto* eventRecord=attributes.image.Find(0x5cea9d46u,event.collectionKey);
    const bool overrideCharacters=!careerMode && eventRecord && attributes.Flag(*eventRecord,0xff5ee5d6u);
    for(unsigned i=0;i<requested;++i)
        characters[i+1]=route.OpponentCharacter(i,overrideCharacters);
    std::vector<race::native::NativeRaceSpawn> grid;
    if(!route.BuildGrid(characters,grid,error))return false;
    for(const auto& spawn:grid) {
        const float square=spawn.pose.forward[0]*spawn.pose.forward[0]+spawn.pose.forward[2]*spawn.pose.forward[2];
        if(!(square>0)||!std::isfinite(square)) {error="race grid has no finite planar heading";return false;}
    }
    next->playerSpawn=Pose(grid[0].pose);
    if(requested&&!eventRecord) {
        error="opponent route belongs to a different gameplay event";return false;
    }
    // InitializeRace61DA30 uses the driver's current performance and the
    // maximum authored character rating in career, independent of FE unlocks.
    float minimum=0;
    if(careerMode)for(unsigned i=1;i<characters.size();++i) {
        const auto* character=attributes.image.Find(0x5cea9d46u,characters[i]);
        if(character)minimum=std::max(minimum,std::bit_cast<float>(attributes.Number(*character,0xb1ece070u)));
    }
    std::array<float,3> playerPerformance{};
    bool playerPerformanceValid=false;
    const auto* profileRide=catalog.FindRecord(playerRide?playerRide->recordKey:catalog.DefaultRecordKey());
    if(profileRide && profileRide->performanceValid && (!playerRide ||
       (profileRide->physicsKey==playerRide->physicsKey && profileRide->upgrades==playerRide->upgrades))) {
        playerPerformance=profileRide->performance;
        playerPerformanceValid=true;
    } else if(playerRide) {
        frontend::native::NativeCarPerformance performance;
        if(!performance.Load(root,error))return false;
        // ObjectExtents::Read leaves an unreported participant out of Grow.
        playerPerformanceValid=performance.Read(*playerRide,playerPerformance,error);
        if(!playerPerformanceValid)playerPerformance={};
    }
    next->playerPerformanceValues=playerPerformance;
    next->playerPerformanceValid=playerPerformanceValid;
    // PVehicle689020 copies the successful explicit constructor packet before
    // its flag8/ResolveHandleWords fallback; GetPerformance688270 returns it.
    if(!constructorPerformance.empty()) {
        if(constructorPerformance.size()!=3){error="invalid constructor performance packet";return false;}
        std::memcpy(next->playerPerformanceValues.data(),constructorPerformance.data(),3*sizeof(float));
        next->playerPerformanceValid=true;
    }
    if(requested&&!next->catchUp.Initialize(attributes,event.collectionKey,careerMode,catchUp,adaptiveDifficulty,event.type,error))return false;
    const auto eligible=catalog.RaceVehicles(playerPerformance,minimum);
    // Racecar construction is player first, then the authored opponent roster.
    // The player task consumes a phase even when no opponents are requested.
    next->playerActionTaskPhase=AcquireNativePerpTaskPhase();
    for(unsigned i=0;i<requested;++i) {
        auto opponent=std::make_unique<Impl::Opponent>();
        opponent->characterKey=characters[i+1];
        opponent->actionTaskProgress=-AcquireNativePerpTaskPhase();
        const auto* character=attributes.image.Find(0x5cea9d46u,opponent->characterKey);
        if(opponent->characterKey&&!character) {error="authored opponent character is absent from gameplay vault";return false;}
        const std::string vehicle=character?attributes.Text(*character,0xf833c06fu):std::string{};
        const auto preset=character?attributes.Text(*character,0x416a8409u):std::string{};
        if(!preset.empty()) {
            if(!frontend::native::ReadNativePresetCarRide(root,preset,opponent->ride,error))return false;
        } else {
            if(vehicle.empty() && eligible.empty()) {error="race has no eligible opponent vehicles";return false;}
            const unsigned key=vehicle.empty()?eligible[i%eligible.size()]:nfs::HashString(vehicle.c_str());
            // CreateVehicle5E8E60 builds a new custom ride for this pvehicle.
            if(!catalog.RandomRaceRide(key,opponent->ride,error))return false;
        }
        if(opponent->ride.modelName.empty()) {error="opponent frontend record has no model name";return false;}
        const auto pose=Pose(grid[i+1].pose);
        opponent->spawn=pose;
        // PickBehavior67F0D0 selects SuspensionSimple for car driverClass3.
        if(!opponent->vehicle.Initialize(root,opponent->ride.physicsKey,pose,error,opponent->ride.modelName,
              opponent->ride.hasUpgradePackage?std::span<const unsigned>(opponent->ride.upgrades):std::span<const unsigned>{},
              false,car::DrivingSuspension::Simple)) {
            error="opponent "+opponent->ride.modelName+": "+error;return false;
        }
        opponent->vehicle.SetHumanDriver(false);
        opponent->catchUp.Initialize();
        if(event.type==2)opponent->vehicle.EnableDragster(true,false);
        const auto parameters=opponent->vehicle.Parameters();
        if(!(parameters.maxSpeed>0)||!(parameters.steeringPeriod>0)||
           !std::isfinite(parameters.maxSpeed)||!std::isfinite(parameters.steeringPeriod)||
           !std::isfinite(parameters.minGrip)||!std::isfinite(parameters.maxGrip)) {
            error="opponent physics has no measured speed/grip/steering parameters";return false;
        }
        opponent->tuning.maximumSpeed=parameters.maxSpeed;
        opponent->tuning.minimumGrip=parameters.minGrip;
        opponent->tuning.maximumGrip=parameters.maxGrip;
        opponent->tuning.steeringPeriod=parameters.steeringPeriod;
        // ComputeSkill408E30 dispatches by race mode. Quick Race is mode0;
        // the career-only mode2 reads authored SkillLevel and saved rating.
        constexpr float plainSkill[]{.15f,.4f,.8f}; // 890730.
        constexpr float catchUpSkill[]{.15f,.4f,1.f}; // 890724.
        opponent->tuning.skill=(catchUp?catchUpSkill:plainSkill)[difficulty];
        if(careerMode) {
            opponent->tuning.skill=character?std::clamp(
                float(std::bit_cast<int>(attributes.Number(*character,0x3b798aa2u)))*.01f,0.f,1.f):0.f;
            constexpr float positiveSamples[]{.5f,.75f,1.f}; // 8906CC+40.
            constexpr float negativeSamples[]{.5f,.375f,.25f}; // 8906CC+4c.
            const math::SampleTable adaptive{3,0,1,2,adaptiveDifficulty>0?positiveSamples:negativeSamples};
            opponent->tuning.skill=math::WithPrecision([&]<class Real>() {
                volatile float adjusted=static_cast<float>(Real(adaptive.Sample(opponent->tuning.skill))*
                    Real(std::clamp(adaptiveDifficulty,-1.f,1.f))+Real(opponent->tuning.skill));
                return std::clamp(float(adjusted),0.f,1.f);
            });
        }
        const auto& driving=opponent->vehicle.Attributes();
        const auto reference=driving.Value(nfs::HashString("pvehicle"),opponent->ride.physicsKey,0x22515733u);
        const auto strength=driving.Value(Word(reference),Word(reference,4),0xec57e16bu);
        opponent->tuning.strength=std::bit_cast<float>(Word(strength));
        opponent->accelerationStrength=std::bit_cast<float>(Word(driving.Value(Word(reference),Word(reference,4),0xcc320329u)));
        if(!std::isfinite(opponent->tuning.strength)||!(opponent->tuning.strength>0)) {
            error="opponent requires its real driver speed-strength collection (pvehicle22515733/ec57e16b)";return false;
        }
        if(!std::isfinite(opponent->accelerationStrength)||!(opponent->accelerationStrength>0)) {
            error="opponent has invalid acceleration-strength attributes";return false;
        }
        if(!opponent->performance.Initialize(driving,error))return false;
        // RaceSession::StartNavigator uses the body at action activation.
        // Startup NIS may move it away from this authored constructor grid.
        next->entries.push_back(std::move(opponent));
    }
    impl_=std::move(next);error.clear();return true;
}
bool NativeRaceOpponents::PlaceOnGround(const car::DrivingWorld& world,std::string& error) {
    if(!impl_->route) {error="opponent collection has no race route";return false;}
    for(auto& owned:impl_->entries) {
        if(!owned->vehicle.PlaceOnGround(world,error)) {
            error="opponent "+owned->ride.modelName+": "+error;return false;
        }
        owned->progress.Reset();
        if(!owned->progress.Update(*impl_->route,owned->vehicle.State().body.data()+12,error))return false;
    }
    error.clear();return true;
}
void NativeRaceOpponents::SaveStartPositions() {
    for(auto& entry:impl_->entries)
        entry->spawn={entry->vehicle.State().body,entry->vehicle.State().velocity};
}
bool NativeRaceOpponents::RestartDrag(const car::DrivingWorld& world,std::string& error) {
    if(!impl_->route) {error="opponent collection has no race route";return false;}
    for(auto& owned:impl_->entries) {
        auto& entry=*owned;
        // basicrace.prerace's RestoreStartPositions keeps the saved identity
        // and placement; a new action discards the previous control history.
        auto next=std::make_unique<Impl::Opponent>();
        next->characterKey=entry.characterKey;next->ride=entry.ride;
        next->spawn=entry.spawn;next->tuning=entry.tuning;
        next->accelerationStrength=entry.accelerationStrength;
        if(!next->vehicle.Initialize(entry.vehicle.Attributes().ResourceRoot(),entry.ride.physicsKey,
                entry.spawn,error,entry.ride.modelName,entry.ride.hasUpgradePackage?
                std::span<const unsigned>(entry.ride.upgrades):std::span<const unsigned>{},
                false,car::DrivingSuspension::Simple))return false;
        next->vehicle.SetHumanDriver(false);
        next->vehicle.EnableDragster(true,false);
        if(!next->vehicle.PlaceOnGround(world,error) ||
           !next->performance.Initialize(next->vehicle.Attributes(),error))return false;
        const car::DrivingPose pose{next->vehicle.State().body,next->vehicle.State().velocity};
        if(!impl_->InitializeNavigation(*next,pose,true,error))return false;
        // RestoreStartPositions keeps the AI owner; Reset changes its action
        // and controller histories, not the existing SimTask's live phase.
        next->actionTaskProgress=entry.actionTaskProgress;
        owned=std::move(next);
    }
    impl_->playerCarKey=0;
    error.clear();return true;
}
void NativeRaceOpponents::AppendVehicles(std::vector<car::NativeDrivingVehicle*>& vehicles) {
    for(auto& entry:impl_->entries)if(!entry->eliminated)vehicles.push_back(&entry->vehicle);
}
void NativeRaceOpponents::SetAvoidableVehicles(std::span<const NativeRaceAvoidableVehicle> vehicles) {
    impl_->avoidanceVehicles.assign(vehicles.begin(),vehicles.end());
    impl_->avoidanceDirty=true;
}
void NativeRaceOpponents::AdvanceScriptedTasks(float elapsed) {
    if(!(elapsed>0)||!std::isfinite(elapsed))return;
    for(auto& owned:impl_->entries) {
        if(!owned->eliminated)
            AdvanceNativeRaceActionClock(owned->actionTaskProgress,elapsed);
    }
}

bool NativeRaceOpponents::StartGridRace(std::string& error) {
    if(!impl_->route) {error="opponent collection has no race route";return false;}
    // Admit every navigation first. A failed placement returns its error
    // before Lua staging or any controller/body publication is committed.
    for(auto& owned:impl_->entries) {
        auto& entry=*owned;if(entry.eliminated)continue;
        const auto& state=entry.vehicle.State();
        const car::DrivingPose pose{state.body,state.velocity};
        if(!impl_->InitializeNavigation(entry,pose,false,error))return false;
    }
    for(auto& owned:impl_->entries) {
        auto& entry=*owned;if(entry.eliminated)continue;
        const auto& state=entry.vehicle.State();
        NativeRaceDriverBody body{state.body,state.speed,state.airborne};
        const float forward=(state.velocity[2]*state.body[10]+state.velocity[0]*state.body[8])+
                            state.velocity[1]*state.body[9];
        body.signedSpeed=forward<0?-state.speed:state.speed;
        entry.driver.BeginRoadAction(body);entry.actionStarted=true;
        // BeginAction's new off-path task has period .25 and phase1. The
        // owning AIPerp task retains its live actionTaskProgress.
        entry.offPathTaskProgress=-1.f;
    }
    error.clear();return true;
}

bool NativeRaceOpponents::Step(float elapsed,const car::DrivingWorld& world,
    const car::NativeDrivingVehicle& player,const race::native::NativeRaceProgress& playerProgress,
    std::string& error,bool staging,bool beforeRaceStart) {
    if(!impl_->route) {error="opponent collection has no race route";return false;}
    if(!(elapsed>0)||!std::isfinite(elapsed)) {error="invalid opponent simulation timestep";return false;}
    if(!impl_->entries.empty()&&(!world.scene||!world.collision)) {
        error="opponent simulation requires the shared collision scene and track owner";return false;
    }
    error.clear();
    if(impl_->entries.empty())return true;
    const auto& playerRecord=player.Attributes().Record(attrib::ReferenceKey::Vehicle);
    if(!impl_->entries.empty()&&impl_->playerCarKey!=playerRecord.key) {
        if(!impl_->playerPerformance.Initialize(player.Attributes(),error))return false;
        impl_->playerCarKey=playerRecord.key;
    }
    // SimSystem::ExecuteDynamics precedes the action/engine tasks. Prepare all
    // resident racer bodies before taking any avoidance/AI input snapshots.
    for(auto& owned:impl_->entries) {
        auto& entry=*owned;if(entry.eliminated)continue;
        const auto& body=entry.vehicle.State();
        if(!entry.navigationReady) {
            const car::DrivingPose pose{body.body,body.velocity};
            if(!impl_->InitializeNavigation(entry,pose,impl_->drag,error,!beforeRaceStart))return false;
        }
        entry.vehicle.SetStaging(staging);
        entry.detailedStepPrepared=!impl_->drag&&(entry.progress.finished||world.HasDetailedGround(body.body.data()+12));
        if(entry.detailedStepPrepared&&!entry.vehicle.BeginDrivingStep(elapsed,world)) {
            error="racer dynamics could not begin before its driving task";return false;
        }
    }
    // AIAvoidable43A810 has its own 15 Hz task. Bounds are sampled there;
    // FetchAvoidables/HolePunch below reads each retained vehicle live.
    auto& population=impl_->avoidancePopulation;
    population.clear();
    population.reserve(impl_->avoidanceVehicles.size());
    for(const auto& source:impl_->avoidanceVehicles) {
        const auto* vehicle=source.vehicle;
        if(!vehicle)continue;
        const auto packet=vehicle->AvoidanceSnapshot();
        auto& participant=population.emplace_back();
        participant.identity=participant.registry=participant.driver=vehicle;
        participant.body.matrix=packet.matrix;
        participant.body.velocity=packet.velocity;
        participant.body.extent=packet.extent;
        participant.body.player=vehicle==&player;
        participant.body.driverClass=source.driverClass;
        std::copy_n(packet.matrix.data()+12,3,participant.position.begin());
        participant.radius=std::max(20.f,2.f*packet.speed);
    }
    impl_->avoidanceTaskProgress+=std::min(elapsed*15.f,1.f);
    const bool avoidanceDue=impl_->avoidanceTaskProgress>=1.f;
    if(avoidanceDue)impl_->avoidanceTaskProgress-=1.f;
    const bool refreshAvoidance=avoidanceDue||impl_->avoidanceDirty;
    if(refreshAvoidance) {
        impl_->avoidanceOverlaps.Update(population);
        for(auto& owned:impl_->entries) {
            const auto owner=std::find_if(population.begin(),population.end(),
                [&](const auto& p){return p.identity==&owned->vehicle;});
            owned->avoidableOverlaps.clear();
            if(owner!=population.end())
                impl_->avoidanceOverlaps.GetAvoidables(owner->identity,owned->avoidableOverlaps);
        }
        impl_->avoidanceDirty=false;
    }
    for(auto& owned:impl_->entries) {
        if(owned->eliminated)continue;
        auto& entry=*owned;const auto& body=entry.vehicle.State();
        // EnrollPhysicsTask uses period .25 and phase 1: every four native
        // 60 Hz ticks, initially after eight. Its off-path check has its own
        // clock, independent of the racer action and detailed rigid body.
        entry.offPathTaskProgress+=elapsed*15.f;
        if(entry.offPathTaskProgress>=1.f) {
            entry.offPathTaskProgress-=1.f;
            RecoverNativeRaceRoadPath(entry.navigator,body.body.data()+12,body.body.data()+8,entry.driver.LookAhead(body.speed));
        }
        NativeRaceDriverBody observed{body.body,body.speed,body.airborne};
        const float forwardSpeed=(body.velocity[2]*body.body[10]+body.velocity[0]*body.body[8])+
                                  body.velocity[1]*body.body[9];
        // VehicleSpeed669230 signs the full speed magnitude by forward dot.
        observed.signedSpeed=forwardSpeed<0?-body.speed:body.speed;
        // AIPerpVehicle's task (period .5, flags0) owns race navigation,
        // control decisions and simple physics at 30 Hz. OnDriving408690
        // refreshes detailed steering/reverse/PID before every engine microstep.
        const float actionElapsed=AdvanceNativeRaceActionClock(entry.actionTaskProgress,elapsed);
        if(!(actionElapsed>0)) {
            if(!entry.vehicle.SimplePhysicsActive()&&(!staging||entry.detailedStepPrepared)) {
                const auto input=entry.driver.DriveHeldAction(elapsed,observed,entry.vehicle,staging);
                entry.controls.throttle=input.throttle;entry.controls.brake=input.brake;
                entry.controls.steering=input.steer;entry.controls.handbrake=input.handbrake;
                entry.vehicle.Step(elapsed,entry.controls,world);
                if(!staging&&!beforeRaceStart&&!entry.progress.Update(*impl_->route,entry.vehicle,elapsed,error))return false;
            }
            continue;
        }
        if(beforeRaceStart&&!entry.actionStarted) {
            entry.driver.BeginRoadAction(observed);entry.actionStarted=true;
        }
        const unsigned leg=entry.progress.CurrentLeg(*impl_->route);
        if(leg!=entry.currentLeg) {
            // SetRacerGoal611700 -> RouteGoal cancels the previous seek after
            // publishing the new target. CancelPathFinding770060 downgrades
            // mode3 to2; this synchronous owner has no queued search to unlink.
            if(entry.navigator.navigationMode==3)entry.navigator.navigationMode=2;
            entry.currentLeg=leg;
        }
        const bool simple=!entry.progress.finished&&!world.HasDetailedGround(body.body.data()+12);
        if(!staging&&!beforeRaceStart)impl_->catchUp.Update(entry.catchUp,actionElapsed,entry.progress.fraction*100.f,
            playerProgress.fraction*100.f,impl_->route->Length(),!entry.progress.finished,simple,
            impl_->playerPerformanceValid,impl_->playerPerformanceValues[0],entry.tuning.skill);
        const float effectiveSkill=entry.catchUp.Factor(entry.tuning.skill);
        if(entry.navigator.navigationMode==2&&!entry.progress.finished) {
            const auto& goal=impl_->route->Points()[entry.progress.nextPoint];
            float movedSquare=0;
            for(unsigned axis=0;axis<3;++axis) {
                const float difference=goal.position[axis]-entry.lastPathTarget[axis];
                movedSquare+=difference*difference;
            }
            // AIActionRace::SelectRacePath submits a seek and ignores its result;
            // failure remains this navigator's mode2 road following state.
            // The same target is resubmitted only when it moved or is absent
            // from the trail. One lost entrant never terminates the session.
            if(!entry.pathRequested||!(movedSquare<1.f)||
               !NativeRaceTrailContains(entry.navigator,entry.navigator.field_2da,true)) {
                world::WRoadNav::FindPathNow(&entry.navigator,goal.position.data(),goal.forward.data(),nullptr);
                entry.lastPathTarget=goal.position;entry.pathRequested=true;
            }
        }
        // Earlier entrants may already have integrated their physical step.
        for(auto& participant:population) {
            const auto* vehicle=static_cast<const car::NativeDrivingVehicle*>(participant.identity);
            const auto packet=vehicle->AvoidanceSnapshot();
            participant.body.matrix=packet.matrix;
            participant.body.velocity=packet.velocity;
            participant.body.extent=packet.extent;
        }
        const auto avoidanceBody=entry.vehicle.AvoidanceSnapshot();
        race_avoidance::Input avoidance;
        avoidance.visibilityScratch=entry.visibilityScratch;
        std::copy_n(avoidanceBody.matrix.data()+12,3,avoidance.self.position.begin());
        std::copy_n(avoidanceBody.matrix.data(),3,avoidance.self.facing.begin());
        avoidance.self.velocity=avoidanceBody.velocity;
        avoidance.self.extent=avoidanceBody.extent;
        avoidance.self.speed=avoidanceBody.speed;
        avoidance.self.drag=impl_->drag;
        std::array<race_avoidance::Object,32> fetched;
        race_avoidance::FetchFilter filter;
        // This owner runs ordinary AIActionRace, without an engaged PursuitAI.
        filter.driver=&entry.vehicle;
        const unsigned avoidableCount=race_avoidance::FetchAvoidables(filter,
            entry.avoidableOverlaps,population,fetched);
        avoidance.objects=std::span(fetched.data(),avoidableCount);
        NativeRaceDriverTarget target;
        if(!entry.driver.Navigate(entry.navigator,observed,target,error,&avoidance)) {
            // A missing driving target sets this action's stop flag in the
            // original SelectRacePath. Retry placement on its next frame;
            // the remaining entrants continue their own physical steps.
            std::copy_n(body.body.data()+12,3,target.position.begin());
            target.stopped=true;error.clear();
        }
        target.stopped=target.stopped||entry.progress.finished;
        // PublishRaceDrive's staged arm uses navPosition before occlusion.
        if(staging)std::copy_n(entry.navigator.position,3,target.position.begin());
        // GetPotentialAcceleration 41F9F0, ordinary rigid body branch: no
        // on-rails gravity adjustment, NOS, or pursuit enhancement packet.
        const float fastest=std::max(body.speed,entry.driver.SpeedLimit());
        const float sample=entry.performance.Acceleration(fastest);
        const float minimum=std::min(sample,impl_->playerPerformance.Acceleration(fastest));
        constexpr float samples[]{.65f,1.f};
        const math::SampleTable response{2,0,1,1,samples};
        // Startup rate1 also yields0 through MaximumExtents/InverseLerp's
        // degenerate [1,1] interval.
        constexpr float ramp=0;
        const auto& own=entry.vehicle.Parameters();
        const auto& other=player.Parameters();
        entry.tuning.steeringPeriod=own.steeringPeriod;
        entry.tuning.maximumSpeed=std::min(own.maxSpeed,other.maxSpeed);
        entry.tuning.minimumGrip=std::min(own.minGrip,other.minGrip);
        entry.tuning.maximumGrip=std::min(own.maxGrip,other.maxGrip);
        entry.tuning.potentialAcceleration=math::WithPrecision([&]<class Real>() {
            const Real blend=(Real(sample)-Real(minimum))*Real(ramp)+Real(minimum);
            volatile float value=static_cast<float>(Real(response.Sample(effectiveSkill))*
                Real(entry.accelerationStrength)*blend);
            return value>0?float(value):0.f;
        });
        // AIActionRace DriveSource(+CC/409340) supplies this value to both
        // potential-speed/acceleration arguments and the speed-ramp kernel.
        auto driverTuning=entry.tuning;driverTuning.skill=effectiveSkill;
        const float controlElapsed=simple?actionElapsed:elapsed;
        const auto input=staging?
            entry.driver.PrepareRaceStart(controlElapsed,observed,target,driverTuning,entry.vehicle,actionElapsed):
            entry.driver.Update(controlElapsed,observed,target,driverTuning,entry.vehicle,actionElapsed);
        entry.driver.ResetRecoveredNavigation(entry.navigator);
        auto& controls=entry.controls;
        controls.throttle=input.throttle;controls.brake=input.brake;
        controls.steering=input.steer;controls.handbrake=input.handbrake;
        // Racecar4097C0/42AA80 switches to simple motion when the original
        // player-view collision set has no ground (PVehicle680840/6880E0).
        // Extra CARP retained for distant cars must not change this decision.
        if(staging&&simple) {
            // Residency can change during BeginFrame. Finish an already begun
            // detailed step; an off-world staged owner still remains held.
            if(entry.detailedStepPrepared)entry.vehicle.Step(elapsed,controls,world);
            continue;
        }
        if(simple) {
            const std::array<unsigned,3> destination{
                std::bit_cast<unsigned>(target.position[0]),
                std::bit_cast<unsigned>(target.position[1]),
                std::bit_cast<unsigned>(target.position[2])};
            Impl::SimpleQueries queries(entry);
            entry.vehicle.StepSimplePhysics(actionElapsed,entry.driver.TargetSpeedWord(),destination,queries,world);
        } else entry.vehicle.Step(elapsed,controls,world);
        if(!staging&&!beforeRaceStart&&!entry.progress.Update(*impl_->route,entry.vehicle,simple?actionElapsed:elapsed,error))return false;
    }
    error.clear();return true;
}
const car::DrivingPose& NativeRaceOpponents::PlayerSpawn() const {return impl_->playerSpawn;}
void NativeRaceOpponents::Clear() {
    // AbandonRace60DEB0 unspawns the gameplay characters before SetRoaming.
    impl_->entries.clear();
    impl_->avoidanceVehicles.clear();
    impl_->avoidancePopulation.clear();
    impl_->avoidanceOverlaps={};
    impl_->route=nullptr;
}
unsigned NativeRaceOpponents::Count() const {return unsigned(impl_->entries.size());}
unsigned NativeRaceOpponents::CharacterKey(unsigned index) const {return impl_->entries.at(index)->characterKey;}
unsigned NativeRaceOpponents::CarKey(unsigned index) const {return impl_->entries.at(index)->ride.physicsKey;}
const frontend::native::NativePlayerCarRide& NativeRaceOpponents::Ride(unsigned index) const {return impl_->entries.at(index)->ride;}
const car::DrivingState& NativeRaceOpponents::State(unsigned index) const {return impl_->entries.at(index)->vehicle.State();}
const race::native::NativeRaceProgress& NativeRaceOpponents::Progress(unsigned index) const {return impl_->entries.at(index)->progress;}
void NativeRaceOpponents::Eliminate(unsigned index) {impl_->entries.at(index)->eliminated=true;}
bool NativeRaceOpponents::Eliminated(unsigned index) const {return impl_->entries.at(index)->eliminated;}
}
