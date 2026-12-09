#include "game/audio/speech/native_pursuit_sound_state.h"
#include "game/audio/speech/native_police_dispatch.h"
#include "core/log.h"
#include <cstdlib>
#include <optional>
#include "game/math/scalar/random.h"
#include "game/time/published_clock_ticks.h"
#include "game/math/legacy/lengthof.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/precision_arithmetic.h"
#include "game/car/physics/world_collision_numerics.h"
#include "game/ai/pursuit/native_police_population.h"
#include "game/ai/pursuit/native_perp_task_clock.h"
#include "game/ai/pursuit/native_police_helicopter.h"
#include "game/ai/pursuit/native_pursuit_policy.h"
#include "game/ai/pursuit/cop_placement.h"
#include "game/ai/pursuit/native_cop_approach.h"
#include "game/ai/navigation/native_player_road_navigation.h"
#include "game/ai/navigation/native_traffic_population.h"
#include "game/ai/racing/native_race_driver.h"
#include "game/ai/racing/native_race_navigation.h"
#include "game/math/transforms/transform.h"
#include "game/ai/racing/native_race_performance.h"
#include "game/ai/spawn/spawn_runtime.h"
#include "game/car/parts/native_car_part_resolver.h"
#include "game/attrib/images/native_driving_attributes.h"
#include "game/world/roads/native_road_network.h"
#include "game/world/collision/world_queries.h"
#include "game/sim/random.h"
#include "game/sim/clock.h"
#include "game/runtime/frame.h"
#include "core/hash.h"
#include "game/ai/pursuit/roadblock_layout.h"
#include "game/ai/pursuit/roadblock_decision.h"
#include "platform/game_directory.h"
#include <fstream>
#include <sstream>
#include <utility>
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <functional>
#include <limits>
namespace nfs::ai {
namespace {
using Bytes=std::span<const unsigned char>;
unsigned Word(Bytes b,std::size_t p){unsigned v=0;if(p<=b.size()&&b.size()-p>=4)std::memcpy(&v,b.data()+p,4);return v;}
unsigned Half(Bytes b,std::size_t p){unsigned short v=0;if(p<=b.size()&&b.size()-p>=2)std::memcpy(&v,b.data()+p,2);return v;}
float Number(Bytes b,std::size_t p){return std::bit_cast<float>(Word(b,p));}
float Distance(const float*a,const float*b){float sum=0;for(unsigned i=0;i<3;++i){const float d=a[i]-b[i];sum+=d*d;}return std::sqrt(sum);}
constexpr unsigned ZoneSubject(std::string_view name) {
    unsigned value=0xffffffffu;
    for(unsigned char c:name)value=value*33u+c;
    return value;
}
struct Zone {unsigned kind,subject;float height;std::vector<std::array<float,2>> points;};
bool Contains(const Zone&z,const float*p){bool inside=false;for(std::size_t i=0,j=z.points.size()-1;i<z.points.size();j=i++){const auto&a=z.points[i];const auto&b=z.points[j];if((a[1]>p[1])!=(b[1]>p[1])&&p[0]<(b[0]-a[0])*(p[1]-a[1])/(b[1]-a[1])+a[0])inside=!inside;}return inside;}
}
struct NativePolicePopulation::Impl {
    explicit Impl(NativePolicePopulation* value):owner(value){}
    NativePolicePopulation* owner;
    ~Impl() {
        if(helicopterTrace&&helicopter.State().active) {
            helicopter.Release();
            LogInfo("Native helicopter finished: reason=owner-release");
        }
    }
    struct Entry {
        frontend::native::NativePlayerCarRide ride;
        car::NativeDrivingVehicle vehicle;
        world::WRoadNav navigation{};
        world::InlineCookieTrail trail{};
        NativePlayerRoadNavigation roadSeats;
        NativeRaceDriver driver;
        NativeAiActionClock actionClock;
        NativeRaceDriverTarget actionTarget;
        bool actionPullBrake=false;
        NativeRacePerformance performance;
        NativeCopApproach approach;
        NativeRaceDriverTuning tuning{};
        bool pursuing=false,visible=false,pathRequested=false,directAction=false;
        // AIVehicle::target54 owns the persistent AITarget independently of
        // the transient NativeRaceDriver road-action request.
        const car::NativeDrivingVehicle* pursuitTarget=nullptr;
        bool acquiredVehicle=false,sceneReady=false;
        car::DrivingPose acquisitionPose{};
        bool roadblock=false;
        bool roadActionActive=false;
        bool controlsReady=false;
        bool taskRegistered=false;
        car::DrivingControls pendingControls{};
        float copElapsed=0;
        bool respawnRequested=false,damagedByPerp=false,lostHiddenTarget=false;
        int sirenMarker=-1;
        unsigned sirenStart=unsigned(copy::publishedWorldClockTicks);
        unsigned sirenPhaseStart=sirenStart;
        bool sirenFresh=false;
        float offscreen=0,age=0;
        float visibilityClock=.25f,lastSightingAge=99.f;
        std::string spawnName;
        std::array<float,3> pathTarget{};
        bool tooDamaged=false;
        bool destroyedDetachPending=false,destroyedReported=false;
    };
    struct BreakerZone {
        std::array<float,3> centre;
        float deadline,radius;
    };
    std::vector<BreakerZone> breakerZones;
    struct PropResource {unsigned kind,key;std::string name;};
    std::vector<PropResource> propResources;
    struct Roadblock {
        std::array<float,3> position{},direction{};
        std::vector<Entry*> cars;
        std::vector<unsigned> props;
        unsigned spikes=0;
        bool passed=false;
        bool spikeHit=false;
    };
    std::vector<Roadblock> roadblocks;
    std::vector<NativeRoadblockProp> newProps;
    std::vector<unsigned> removedProps;
    unsigned nextPropIdentity=0x80000000u;
    float roadblockDelay=0;
    bool roadblockReady=false;
    bool LoadRoadblockResources(std::string&);
    bool CreateRoadblock(const car::DrivingWorld&,const car::NativeDrivingVehicle&,std::string&);
    bool UpdateRoadblocks(float,bool,const car::DrivingWorld&,const car::NativeDrivingVehicle&,std::string&);
    void ApplyBreakerZones() {
        // 42E930 runs before patrol/pursuit updates, including the destroyed
        // member survey. Matching a zone invokes Damageable405000.slot1C.
        for(auto& entry:entries) {
            if(entry->vehicle.IsDestroyed())continue;
            const auto& pose=entry->vehicle.State().body;
            for(const auto& zone:breakerZones) {
                const bool inside=math::WithPrecision([&]<class Real>() {
                    const auto round=[](math::Calculation value){return math::RoundCalculation<Real>(value);};
                    const auto dz=round(math::Calculation(pose[14])-zone.centre[2]);
                    const auto dx=round(math::Calculation(pose[12])-zone.centre[0]);
                    const float square=math::StoreCalculation32(round(round(dx*dx)+round(dz*dz)));
                    return math::SquareRootRaw(square)<zone.radius;
                });
                if(!inside)continue;
                entry->vehicle.TotalCopDamage();
                break;
            }
        }
        // Expiry follows the final application, and equality remains live.
        const auto time=sim::SimulationClock::ElapsedSeconds();
        std::erase_if(breakerZones,[&](const auto& zone){return time>zone.deadline;});
    }
    game::SimulationTaskFrameClock taskFrameClock;

    NativePoliceHelicopter helicopter;
    NativeAiActionClock helicopterClock;
    float helicopterCountdown=10;
    bool helicopterPending=false,helicopterCooldownOffer=false;
    NativeAiFormationClock formationClock;
    float taskFrameElapsed=0;
    float nextCopTaskPhase=0;
    void BeginRoadAction(Entry& entry, const NativeRaceDriverBody& body) {
        entry.driver.BeginRoadAction(body);
        entry.roadActionActive = true;
        auto& navigation = entry.navigation;
        navigation.navigationMode = 2;
        navigation.laneType = 0;
        navigation.trailEnabled = 1;
        if (navigation.cookieTrail) {
            navigation.cookieTrail->count = 0;
            navigation.cookieTrail->lastIndex = -1;
        }
        navigation.field_4 = 0;
        UpdateNativeRaceTrail(navigation, 0x40400000u);
        // AIActionRace::PrepareVehicle calls IVehicleAI slot 0x50 with
        // mode 2. ResetDriveToNavigation422610 reseats the navigator at
        // the physical car before the first pursuit path search.
        const float* point = body.matrix.data() + 12;
        world::WRoadNav::InitializeAtPoint(&navigation, point, body.matrix.data() + 8, 0, 1.f);
        navigation.navigationMode = 2;
        if (navigation.field_50) navigation.SnapToSelectableLane();
        entry.pathRequested = false;
    }
    std::optional<audio::NativePursuitSoundState> pursuitSound;
    unsigned nextSoundTick=0;
    void StartPursuit() {
        if(owner->pursuitCameraRequest_)
            owner->pursuitCameraRequest_(owner->pursuitCameraContext_);
        formationClock = {};
        if(!helicopter.State().active)helicopterClock={};
        helicopterCountdown=10;helicopterPending=helicopterCooldownOffer=false;
        for(auto& block:roadblocks) {
            for(auto* unit:block.cars)unit->roadblock=false;
            removedProps.insert(removedProps.end(),block.props.begin(),block.props.end());
        }
        roadblocks.clear();roadblockDelay=0;roadblockReady=false;
        pursuitState.Start(policy.Heat());
        // A new pursuit owner cannot inherit the preceding owner's detach.
        for(auto& unit:entries)unit->destroyedDetachPending=false;
        for(const auto& unit:entries)if(unit->pursuing)pursuitState.RecordGroundAttachment(policy.IsSpecialGroundAttachment(unit->spawnName));
        nextSoundTick=unsigned(copy::publishedWorldClockTicks);
        pursuitSound->ResetPursuit(nextSoundTick);
        for(const auto& unit:entries)
            pursuitSound->RegisterGroundVoice(reinterpret_cast<std::uintptr_t>(unit.get()),unit->ride.modelName,parts);
    }
    void UpdateSound(const car::DrivingState& player) {
        const auto& state=pursuitState.Snapshot();
        if(!pursuit && !pursuitSound->PlayerPursuit())return;
        const unsigned now=unsigned(copy::publishedWorldClockTicks);
        if(std::bit_cast<int>(now-nextSoundTick)<0)return;
        nextSoundTick+=400;
        audio::NativePursuitSoundParticipant participant{};
        participant.identity=reinterpret_cast<std::uintptr_t>(&pursuitState);
        participant.playerPursuit=true;
        participant.inSight=state.timeSinceSeen<7.f;
        participant.ending=!participant.inSight;
        participant.state=state.phase==NativePursuitPhase::Cooldown?2:
                          state.phase==NativePursuitPhase::Busted?3:0;
        participant.level=state.cooldownRemaining;
        std::vector<audio::NativePursuitSoundVehicle> units;
        units.reserve(entries.size());
        for(const auto& unit:entries) {
            audio::NativePursuitSoundVehicle cop{};
            cop.active=true;
            cop.pursuing=unit->pursuing;
            cop.sightAge=unit->lastSightingAge;
            cop.identity=reinterpret_cast<std::uintptr_t>(unit.get());
            cop.distance=Distance(unit->vehicle.State().body.data()+12,player.body.data()+12);
            units.push_back(cop);
        }
        audio::NativePursuitSoundInput input{};
        if(pursuit)input.participants=std::span(&participant,1);
        input.vehicles=units;
        input.playerSpeedMph=player.speed*2.2369363f;
        pursuitSound->StepTask(now,input);
    }
    float sirenDelay=0;
    bool sirenDelayInitialized=false;
    void UpdateSiren(Entry& cop) {
        // PursuitSirenStateEntry 432400 publishes the scheduler's current marker.
        const auto* level=attributes.image.Find(0x551e22b3u,policy.LevelKey());
        const auto* sound=attributes.image.Find(0xbc683501u,0xeec2271au);
        if(!cop.pursuing||!level||!sound) {
            cop.sirenMarker=-1;
            return;
        }
        const auto& image=attributes.image;
        const auto seconds=[&](unsigned address){return std::bit_cast<float>(image.Word(address));};
        const int heatThreshold=static_cast<signed char>(image.Word(sound->base+0xb0));
        const bool intense=int(policy.Heat())>=heatThreshold||
            pursuitState.Snapshot().duration>=seconds(sound->base+0x94);
        // AdvanceSirenSchedule 416B90 and its quiet branch. The phase timer
        // starts at the end of the six-second acquisition period.
        const unsigned now=unsigned(copy::publishedWorldClockTicks);
        const auto elapsed=[now](unsigned stamp){return std::bit_cast<int>(now-stamp)*.00025f;};
        const float since=elapsed(cop.sirenStart);
        // 416D47/416DD9 use one delay shared among all police sirens.
        if(pursuitSound->ParticipantChanges()<=1) {
            if(pursuitSound->Mode()==666) {
                cop.sirenMarker=-1;
                cop.sirenStart=now;
                return;
            }
            if(pursuitSound->Mode()==1 && pursuitSound->Elapsed()<5.f) {
                const auto reroll=[&] {
                    sirenDelay=float(math::RandomScaled(seconds(level->base+0xa4))+seconds(level->base+0xac));
                    sirenDelayInitialized=true;
                };
                if(!sirenDelayInitialized)reroll();
                if(since>sirenDelay && cop.sirenMarker==-1) {
                    cop.sirenPhaseStart=now;
                    cop.sirenMarker=1;
                }
                if(cop.sirenMarker==1 && elapsed(cop.sirenPhaseStart)>.5f) {
                    cop.sirenMarker=-1;
                    cop.sirenStart=now;
                    reroll();
                }
                return;
            }
        }
        if(since<6.f) {
            cop.sirenMarker=intense&&since<3.f?2:1;
            cop.sirenFresh=true;
            return;
        }
        if(cop.sirenFresh) {
            cop.sirenMarker=intense?1:0;
            cop.sirenPhaseStart=now;
            cop.sirenFresh=false;
        }
        const float quiet=elapsed(cop.sirenPhaseStart);
        const float delay=seconds(level->base+0x7c);
        if(quiet>delay+seconds(level->base+0x58)) {
            cop.sirenMarker=0;
            cop.sirenPhaseStart=now;
        } else if(quiet>delay) {
            cop.sirenMarker=1;
        }
    }
    // Each provider borrows a native physical car and its actual navigator;
    // serialized road tags retain the original byte offsets.
    struct Obstacle : spawn::Vehicle {
        car::NativeDrivingVehicle* car=nullptr;
        struct DriverPort:spawn::Driver{Obstacle*owner; } driver;
        struct BodyPort:spawn::Body{Obstacle*owner;} body;
        struct PositionPort:spawn::PositionSource{Obstacle*owner;} position;
        spawn::TagRecord record{};
        void Bind(car::NativeDrivingVehicle*value,const world::WRoadNav*nav){
            car=value;
            static const spawn::VehicleTable vehicleTable=[] {spawn::VehicleTable t{};
                t.ReadDriver=[](spawn::Vehicle*p)->spawn::Driver*{return &static_cast<Obstacle*>(p)->driver;};
                t.ReadBody=[](spawn::Vehicle*p)->spawn::Body*{return &static_cast<Obstacle*>(p)->body;};
                t.IsActive=[](spawn::Vehicle*){return 1u;};t.MatchesSpawn=[](spawn::Vehicle*){return 0u;};return t;}();
            static const spawn::DriverTable driverTable=[] {spawn::DriverTable t{};t.ReadTarget=[](spawn::Driver*p)->spawn::PositionSource*{return &static_cast<DriverPort*>(p)->owner->position;};return t;}();
            static const spawn::BodyTable bodyTable=[] {spawn::BodyTable t{};t.ReadRecord=[](spawn::Body*p){return &static_cast<BodyPort*>(p)->owner->record;};return t;}();
            static const spawn::PositionTable positionTable=[] {spawn::PositionTable t{};t.ReadPosition=[](spawn::PositionSource*p)->const float*{return static_cast<PositionPort*>(p)->owner->car->State().body.data()+12;};return t;}();
            table=&vehicleTable;driver.table=&driverTable;driver.owner=this;body.table=&bodyTable;body.owner=this;position.table=&positionTable;position.owner=this;
            record.kind=nav?nav->navigationMode:2;record.first=nav?nav->field_2c1:0;record.alternateFirst=nav?nav->field_2c3:0;record.second=nav?static_cast<signed char>(nav->segmentEnd):0;
        }
    };
    std::filesystem::path root;
    NativePursuitPolicy policy;
    NativePursuitState pursuitState;
    NativePursuitCircles circles;
    NativeRacePerformance playerPerformance;
    bool playerPerformanceReady=false;
    std::array<float,3> lastKnown{},lastHeading{};
    attrib::NativeAttributeAccess attributes;
    frontend::native::NativeCarPartResolver parts;
    world::NativeRoadNetwork roads;
    world::RoadNavigationBindings movement{};
    world::RoadSearchBindings search{};
    world::WRoadNav probeNavigation{};
    NativePlayerRoadNavigation playerRoad;
    world::WRoadNav playerDrivingNavigation{};
    world::InlineCookieTrail playerDrivingTrail{};
    std::vector<Zone> zones;
    std::vector<std::unique_ptr<Entry>> entries;
    std::vector<NativePoliceSpawn> authoredRequests;
    std::vector<std::unique_ptr<Entry>> authoredCache;
    Entry* authoredPreparation=nullptr;
    std::vector<Obstacle> obstacles;
    std::vector<spawn::Vehicle*> obstacleViews;
    spawn::Vehicle*const volatile* obstacleBase=nullptr;
    unsigned obstacleCount=0;
    std::array<int,50> candidates{};
    int highWater=0,writeCursor=0,scanCursor=0,expireCursor=0;
    unsigned laneCursor=0,revision=0;
    float minimumDistance=150,maximumDistance=400,refreshCountdown=60;
    float call911Time=0;
    NativePerpTaskClock perpTaskClock;
    int dispatchIntensityHeat=0;
    float dispatchIntensitySeconds=0;
    float managerProgress=-0.0f;
    float AdvanceManagerClock(float scaledStep,float unscaledStep) {
        // PrepareRuntimeTracking registers period .5, phase0, flags0.
        // SimTask6ECD90 advances unscaled tick phase, then passes this
        // tick's scaled step divided by that fraction (not accumulated dt).
        const unsigned rate=static_cast<unsigned>(std::lround(1.0f/unscaledStep));
        const float fraction=game::SimulationTaskFraction(0.5f,rate);
        managerProgress=float(math::Calculation(managerProgress)+fraction);
        if(!(managerProgress>=1.0f))return 0;
        const float elapsed=float(math::Calculation(scaledStep)/fraction);
        managerProgress=float(math::Calculation(managerProgress)-1.0f);
        return elapsed;
    }
    float detectionRange=150,nearbyRange=50;
    float nearestPursuitVehicle=std::numeric_limits<float>::max();
    std::array<float,3> observer{},shift{};
    std::array<float,3> cameraDirection{};
    bool helicopterCameraReady=false,helicopterTunnel=false;
    bool helicopterTrace=std::getenv("ROCKPORT_RACE_TRACE")!=nullptr;
    bool observed=false,pursuit=false,pursuitRequested=false,epicPursuit=false;
    float lastOffenceAge=std::numeric_limits<float>::max();
    unsigned pendingInfractions=0,attachedVehicles=0;
    float attachmentCountdown=0;
    std::string pendingName;
    spawn::AdmissionRuntime admission{};
    spawn::CandidateRuntime spawnRuntime{};
    void Navigator(world::WRoadNav&n,unsigned mode=1){n={};n.movementBindings=&movement;n.searchBindings=&search;n.navigationMode=int(mode);n.field_7c=mode==1?0:1;n.field_54=1;n.field_2da=0xffff;}
    unsigned Refresh(unsigned reply){
        const int stop=std::min(scanCursor+20,int(roads.SegmentCount()));
        float origin[]{observer[0]+shift[0],observer[1],observer[2]+shift[2]};
        const auto segments=roads.Segments(),nodes=roads.Nodes();
        for(int i=scanCursor;i<stop;++i){const unsigned p=unsigned(i)*22;if((segments[p+10]&3)||Half(segments,p+4)*movement.sampling.road.lengthScale(movement.sampling.road.records.context)<10)continue;
            const float*a=reinterpret_cast<const float*>(nodes.data()+Half(segments,p)*32),*b=reinterpret_cast<const float*>(nodes.data()+Half(segments,p+2)*32);
            if(Distance(origin,a)>maximumDistance&&Distance(origin,b)>maximumDistance)continue;
            candidates[writeCursor]=i;if(++writeCursor>highWater)highWater=writeCursor;if(writeCursor>=50)writeCursor=0;
        }
        scanCursor=stop>=int(roads.SegmentCount())?0:stop;
        const int limit=std::min(expireCursor+5,50);
        for(int i=expireCursor;i<limit;++i){const int index=candidates[i];if(index<0)continue;const unsigned p=unsigned(index)*22;
            const float*a=reinterpret_cast<const float*>(nodes.data()+Half(segments,p)*32),*b=reinterpret_cast<const float*>(nodes.data()+Half(segments,p+2)*32);
            if(Distance(origin,a)>maximumDistance+50&&Distance(origin,b)>maximumDistance+50)candidates[i]=-1;
        }
        expireCursor=limit>=50?0:limit;return reply;
    }
    void BindRuntime(){
        admission={this,&minimumDistance,&maximumDistance,
            [](void*p,spawn::OutputArgument&out){std::copy_n(static_cast<Impl*>(p)->observer.data(),3,out.point);return 1u;},
            [](void*p,const float*point,unsigned kind,unsigned){for(const auto&z:static_cast<Impl*>(p)->zones)if(z.kind==kind&&Contains(z,point))return 1u;return 0u;},
            &obstacleBase,&obstacleCount};
        spawnRuntime={this,[](void*p,unsigned reply){return static_cast<Impl*>(p)->Refresh(reply);},&highWater,candidates.data(),movement.sampling.road,&sim::SimulationRandom::Shared(),&laneCursor,
            {this,[](void*p){auto&s=*static_cast<Impl*>(p);s.Navigator(s.probeNavigation);return &s.probeNavigation;},[](void*,world::WRoadNav*){}},&admission};
    }
    void Obstacles(const car::NativeDrivingVehicle&player,const NativeTrafficPopulation&traffic){
        std::vector<car::NativeDrivingVehicle*> field{const_cast<car::NativeDrivingVehicle*>(&player)};
        const_cast<NativeTrafficPopulation&>(traffic).AppendVehicles(field);
        for(auto&e:entries)field.push_back(&e->vehicle);
        obstacles.clear();obstacles.resize(field.size());obstacleViews.clear();
        for(unsigned i=0;i<field.size();++i){const world::WRoadNav*nav=i==0?nullptr:i<=traffic.Count()?&traffic.Navigator(i-1):&entries[i-1-traffic.Count()]->navigation;
            obstacles[i].Bind(field[i],nav);obstacleViews.push_back(&obstacles[i]);}
        obstacleBase=obstacleViews.data();obstacleCount=unsigned(obstacleViews.size());
    }
    const std::string* ChooseCar(){
        unsigned total=0;const auto excluded=nfs::HashString("copheli"); // Unranked kind,419AE0.
        for(const auto&c:policy.Cars())if(nfs::HashString(c.name.c_str())!=excluded)total+=c.weight;
        const unsigned draw=sim::SimulationRandom::Shared().Next();
        int remaining=std::bit_cast<int>(draw*total)>>16;
        for(const auto&c:policy.Cars())if(nfs::HashString(c.name.c_str())!=excluded){remaining=std::bit_cast<int>(unsigned(remaining)-c.weight);if(remaining<0)return &c.name;}
        return nullptr;
    }
    const std::string* ChoosePursuitCar(bool airSupport=true){
        const auto& tuning=policy.Helicopter();
        // 42BA50 ranks the verbatim copheli quota only after the independent
        // timer and support's strict minimum-duration tests.
        const bool ranked=airSupport && helicopterCountdown<0 &&
            tuning.minimumDelay<pursuitState.Snapshot().duration;
        if(ranked && helicopterCooldownOffer) {
            helicopterCooldownOffer=false;
            if(pursuitState.Snapshot().timeSinceSeen>=7 && !helicopter.State().active &&
               sim::SimulationRandom::Shared().FloatRange(100.f)<=tuning.chance)
                helicopterPending=true;
        }
        if(airSupport && helicopterPending) {
            static const std::string name="copheli";return &name;
        }
        // SplitAcrossRecords424110's ordinary ground rows, followed by
        // SelectRequestedVehicle42BA50's remaining demand and row weights.
        const auto& roster=policy.Cars();unsigned total=0;
        for(const auto& row:roster)if(nfs::HashString(row.name.c_str())!=nfs::HashString("copheli"))total+=row.weight;
        int remaining=int(std::min({policy.PursuitAllowance(),8u,total}));
        unsigned selectedWeight=0;std::vector<unsigned> weights(roster.size());
        for(unsigned i=0;i<roster.size();++i){const auto& row=roster[i];
            if(nfs::HashString(row.name.c_str())==nfs::HashString("copheli")) {
                // SplitAcrossRecords424110 copies this distinguished row
                // verbatim. It does not consume any ordinary-ground quota.
                if(ranked && row.weight && !helicopter.State().active)
                    weights[i]=row.selectionWeight?row.selectionWeight:100;
                selectedWeight+=weights[i];continue;
            }
            const int quota=total?math::WithPrecision([&]<class Real>(){
                const auto share=math::RoundCalculation<Real>(math::Calculation(row.weight)*remaining/total);
                return math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(share+.5f));
            }):0;
            remaining-=quota;total-=row.weight;
            const auto held=unsigned(std::count_if(entries.begin(),entries.end(),[&](const auto& e){return e->pursuing&&e->spawnName==row.name;}));
            if(quota>0&&held<unsigned(quota))weights[i]=row.selectionWeight?row.selectionWeight:100;
            selectedWeight+=weights[i];
        }
        if(!selectedWeight)return nullptr;
        int budget=std::bit_cast<int>(sim::SimulationRandom::Shared().Next()*selectedWeight)>>16;
        for(unsigned i=0;i<roster.size();++i){budget=std::bit_cast<int>(unsigned(budget)-weights[i]);if(budget<0)return &roster[i].name;}
        return nullptr;
    }
    bool PursuitLocation(Entry& entry,const car::NativeDrivingVehicle& player) {
        // PlaceInPursuit430E60 uses the subject's road look-ahead while active;
        // its ordinary road-candidate branch is selected only in cooldown.
        struct PursuitPort : cop::PlacementPursuit {
            cop::PlacementSubject* subject=nullptr;
            bool cooling=false;
            int Kind() override {return cooling?2:0;}
            cop::PlacementSubject* Subject() override {return subject;}
            void Attach(cop::PlacementVehicle&) override {}
        } pursuitPort;
        struct DriverPort : cop::PlacementDriver {
            PursuitPort* pursuit=nullptr;
            world::WRoadNav* navigation=nullptr;
            const float* point=nullptr;
            cop::PlacementPursuit* Pursuit() override {return pursuit;}
            const float* Position() override {return point;}
            world::WRoadNav* Road() override {return navigation;}
        } driverPort;
        struct SubjectPort : cop::PlacementSubject {
            DriverPort* driver=nullptr;
            const car::NativeDrivingVehicle* vehicle=nullptr;
            const float* Position() override {return vehicle->State().body.data()+12;}
            cop::PlacementDriver& Driver() override {return *driver;}
            const float* BodyDirection() override {return vehicle->State().body.data()+8;}
            bool FillSteering(float* out) override {std::copy_n(BodyDirection(),3,out);return true;}
            int SpawnPermission() override {return 0;}
        } subjectPort;
        struct MoverPort : cop::PlacementMover {
            world::WRoadNav* navigation=nullptr;
            bool HasPatrolInterface() override {return true;}
            void PlaceOnRoad(unsigned segment,unsigned direction,unsigned progress) override {
                navigation->navigationMode=1;navigation->laneType=1;
                world::WRoadNav::InitializeAtSegment(navigation,segment,direction,progress);
            }
            bool PlaceAtPoint(const float* point,const float* heading) override {
                world::WRoadNav::InitializeAtPoint(navigation,point,heading,0,0);
                return navigation->field_50!=0;
            }
            bool PlaceAtNavigator(world::WRoadNav& nav) override {*navigation=nav;return nav.field_50!=0;}
            void Activate() override {}
        } moverPort;
        struct VehiclePort : cop::PursuitPlacementVehicle {
            MoverPort* mover=nullptr;
            void Reset() override {}
            bool Place(const float* point,const float* heading) override {return mover->PlaceAtPoint(point,heading);}
            void Activate() override {}
            void Patrol() override {}
            cop::PlacementMover& Mover() override {return *mover;}
        } vehiclePort;
        const auto& state=player.State();
        playerRoad.UpdateLookAhead(state.body.data()+12,state.body.data()+8,state.velocity.data());
        pursuitPort.cooling=pursuitState.Snapshot().phase==NativePursuitPhase::Cooldown;
        pursuitPort.subject=&subjectPort;
        driverPort.pursuit=&pursuitPort;driverPort.navigation=&playerRoad.Road();
        driverPort.point=playerRoad.LookAhead().data();
        subjectPort.driver=&driverPort;subjectPort.vehicle=&player;
        moverPort.navigation=&entry.navigation;vehiclePort.mover=&moverPort;
        cop::CopPlacementSettings settings{0,0,0,0,minimumDistance};
        unsigned active=0;
        const spawn::NavigatorOwner pursuitNavigator{this,
            [](void* p){auto& s=*static_cast<Impl*>(p);s.Navigator(s.probeNavigation,2);s.probeNavigation.field_54=0;return &s.probeNavigation;},
            [](void*,world::WRoadNav*){}};
        cop::CopPlacementContext context{settings,admission,spawnRuntime,pursuitNavigator,active};
        cop::PursuitPlacementRequest request{&pursuitPort,&vehiclePort};
        return cop::PlaceVehicleInPursuit(context,request);
    }
    bool ResolveRide(const std::string& name,frontend::native::NativePlayerCarRide& ride,std::string& error) const {
        ride.physicsKey=nfs::HashString(name.c_str());
        const auto* vehicle=attributes.image.Find(0x4a97ec8fu,ride.physicsKey);
        if(!vehicle){error="authored police pvehicle is absent: "+name;return false;}
        ride.modelName=attributes.image.String(attributes.image.Pointer(vehicle->base+0x1c));
        if(ride.modelName.empty()){error="authored police model name is absent";return false;}
        for(unsigned slot=0;slot<ride.parts.size();++slot)
            ride.parts[slot]=static_cast<std::int16_t>(parts.Resolve(ride.modelName,slot,0));
        return true;
    }
    bool Spawn(const car::DrivingWorld&world,std::string&error,bool pursuing=false,
               const car::NativeDrivingVehicle* startupTarget=nullptr,
               const car::NativeDrivingVehicle* pursuitTarget=nullptr,
               const car::DrivingPose* authored=nullptr,
               std::unique_ptr<Entry>* acquisition=nullptr){
        // 430D90 acquires a model before querying a location. An unsuccessful
        // placement retains that inactive acquisition for the next attempt.
        if(pendingName.empty()) {
            const auto*chosen=pursuing?ChoosePursuitCar():ChooseCar();
            if(!chosen){if(pursuing)return true;error="authored pursuit level has no road police car";return false;}
            pendingName=*chosen;
        }
        if(nfs::HashString(pendingName.c_str())==nfs::HashString("copheli")) {
            const auto* target=pursuitTarget?pursuitTarget:startupTarget;
            if(!target || helicopter.State().active)return true;
            // Acquire4269A0 is separate from the ground-car rig. The aircraft
            // owns its own placement and AI command state.
            if(!attributes.image.Find(nfs::HashString("pvehicle"),nfs::HashString("copheli"))) {
                error="missing authored helicopter pvehicle";return false;
            }
            world::WRoadNav navigation;Navigator(navigation,2);navigation.field_54=0;
            if(!helicopter.Deploy(target->State(),navigation))return true;
            helicopter.RefillFuel(policy.Helicopter().fuelDuration);
            if(helicopterTrace) {
                const auto& heli=helicopter.State();
                LogInfo("Native helicopter created: model=copheli position=%.6f,%.6f,%.6f fuel=%.6f",
                    double(heli.pose[12]),double(heli.pose[13]),double(heli.pose[14]),double(heli.fuelRemaining));
            }
            helicopterPending=false;
            attachmentCountdown=policy.AttachmentDelay(attachedVehicles);++attachedVehicles;
            pursuitState.RecordHelicopterAttachment();
            pendingName.clear();++revision;return true;
        }
        auto e=acquisition?std::move(*acquisition):std::make_unique<Entry>();
        // Failed placement retains the same inactive acquisition, as41ECD0.
        struct ReturnAcquisition {
            std::unique_ptr<Entry>& entry;std::unique_ptr<Entry>* cache;
            ~ReturnAcquisition(){if(cache&&entry)*cache=std::move(entry);}
        } returnAcquisition{e,acquisition};
        e->spawnName=pendingName;
        if(!ResolveRide(pendingName,e->ride,error))return false;
        e->pursuing=pursuing;
        e->pursuitTarget=pursuing?(pursuitTarget?pursuitTarget:startupTarget):nullptr;
        Navigator(e->navigation,pursuing?2:1);e->navigation.laneType=pursuing?0:1;
        // AIVehicle::ConfigureVehicleNavigation installs +54=0 for a police
        // driver. Its own road seat must retain junctions (785A00).
        e->navigation.field_54=0;
        // PlaceInPursuit430EB7 consumes a draw after acquiring each requested
        // reinforcement, including retries whose placement will fail.
        if(pursuing&&!startupTarget&&!pursuitTarget&&!authored)sim::SimulationRandom::Shared().Next();
        if(authored){
            // SpawnCop_60A670 forwards this exact authored placement to
            // AICopManager::SpawnByName; it does not ask random spawn seating.
            world::WRoadNav::InitializeAtPoint(&e->navigation,authored->transform.data()+12,
                authored->transform.data()+8,1,1);
        }else if(startupTarget){
            // SpawnPursuitVehicle42EA90 reads reach80 while +111 is set.
            // FindPursuitSpawnPosition41EED0 seats policy0 at the subject,
            // advances that reach and checks admission without view bounds.
            // The temporary navigator has no junction exclusion (+54).
            // The player subject rejects shortcut permission, selecting +53.
            e->navigation.field_54=0;
            e->navigation.field_53=1;
            world::WRoadNav::SetPathPolicy(&e->navigation,0);
            const auto& target=startupTarget->State().body;
            world::WRoadNav::InitializeAtPoint(&e->navigation,target.data()+12,target.data()+8,0,0);
            if(!e->navigation.field_50){
                e->navigation.field_53=0;
                world::WRoadNav::InitializeAtPoint(&e->navigation,target.data()+12,target.data()+8,0,0);
                if(!e->navigation.field_50)return true;
            }
            e->navigation.Advance(0x42a00000u,target.data()+8,0);
            if(!spawn::CheckPosition(admission,e->navigation.position,0,0,0,false))return true;
        }else if(pursuitTarget){
            if(!PursuitLocation(*e,*pursuitTarget))return true;
        }else{
            short segment=0;signed char lane=0;unsigned progress=0;
            if(!spawn::GetSpawnLocation(spawnRuntime,&segment,&lane,&progress))return true;
            world::WRoadNav::InitializeAtSegment(&e->navigation,unsigned(segment),static_cast<unsigned char>(lane),progress);
        }
        if(!e->navigation.field_50)return true;
        car::DrivingPose pose;
        const float length=std::hypot(e->navigation.segmentDirection[0],e->navigation.segmentDirection[2]);if(!(length>0))return true;
        // FindPursuitSpawnPosition reverses the complete road heading.
        // PVehicle6858AF builds its placement frame from all three components.
        const float direction=startupTarget?-1.f:1.f;
        const float heading[3]{direction*e->navigation.segmentDirection[0],
            direction*e->navigation.segmentDirection[1],direction*e->navigation.segmentDirection[2]};
        math::Matrix4::BuildDirectionFrame(pose.transform.data(),heading,nullptr);
        std::copy_n(e->navigation.position,3,pose.transform.data()+12);
        if(authored)pose=*authored;
        float height;if(!world.scene||!world::WorldHeightAtPoint(*world.scene,pose.transform.data()+12,&height,nullptr))return true;
        // Another authored node can reuse an inactive acquisition after a
        // placement miss. Relocate that same public vehicle owner as42E6C0.
        if(e->acquiredVehicle && (e->acquisitionPose.transform!=pose.transform ||
                e->acquisitionPose.velocity!=pose.velocity)) {
            if(!e->vehicle.Reset(pose,error))return false;
            e->acquisitionPose=pose;
        }
        if(!e->acquiredVehicle &&
           !e->vehicle.Initialize(root,e->ride.physicsKey,pose,error,e->ride.modelName,{},false,car::DrivingSuspension::Simple))return false;
        if(!e->vehicle.EnableCopDamage(error))return false;
        // PursuitVehicleConstruction43B1C0 captures data90D618 before the
        // constructor advances its shared phase by one eighth.
        e->actionClock.SetPhase(nextCopTaskPhase);
        nextCopTaskPhase = float(math::Calculation(nextCopTaskPhase) + 0.125f);
        if (nextCopTaskPhase >= 1.0f) nextCopTaskPhase = 0;
        e->vehicle.SetHumanDriver(false);if(!e->vehicle.PlaceOnGround(world,error)){error.clear();return true;}
        if(startupTarget){
            // ResetVehicleToRoadPos422730 operates on the driver's own navigator.
            Navigator(e->navigation,2);
            e->navigation.field_54=0;
            const auto& placed=e->vehicle.State().body;
            world::WRoadNav::InitializeAtPoint(&e->navigation,placed.data()+12,placed.data()+8,1,1);
            if(!e->navigation.field_50)return true;
        }
        e->navigation.field_88=e->vehicle.HalfExtents()[0];e->trail.ring.capacity=32;e->trail.ring.lastIndex=-1;
        e->navigation.cookieTrail=&e->trail.ring;e->navigation.trailEnabled=1;UpdateNativeRaceTrail(e->navigation,0);
        const auto p=e->vehicle.Parameters();e->tuning={p.maxSpeed,p.minGrip,p.maxGrip,1,1,0,p.steeringPeriod};
        if(!e->performance.Initialize(e->vehicle.Attributes(),error))return false;
        if(!e->approach.Initialize(e->vehicle,error))return false;
        if(!e->driver.InitializePursuit(e->vehicle,error))return false;
        e->roadSeats.Bind(movement);
        if(pursuing){
            // AttachGroundVehicle installs ConditionalTraffic43B800. Its
            // constructor activates Race, without running its first Update.
            const auto& state = e->vehicle.State();
            NativeRaceDriverBody body{state.body,state.speed,state.airborne};
            const float along = state.velocity[0] * state.body[8] +
                state.velocity[1] * state.body[9] + state.velocity[2] * state.body[10];
            body.signedSpeed = along < 0 ? -state.speed : state.speed;
            BeginRoadAction(*e, body);
            world::WRoadNav::SetPathPolicy(&e->navigation,1);
            attachmentCountdown=policy.AttachmentDelay(attachedVehicles);++attachedVehicles;
            if(pursuit)pursuitState.RecordGroundAttachment(policy.IsSpecialGroundAttachment(e->spawnName));
        }
        if(pursuit)pursuitSound->RegisterGroundVoice(reinterpret_cast<std::uintptr_t>(e.get()),e->ride.modelName,parts);
        entries.push_back(std::move(e));pendingName.clear();++revision;return true;
    }
    void RetirePatrols(const car::NativeDrivingVehicle& player) {
        // JudgePatrol4314C0 asks SpawnManager::RespawnAvailable419E20,
        // then AIVehicle::CanRespawn408A20. CopCar431EF0 increments age
        // independently of on-screen time; these are eight/ten-second gates.
        std::erase_if(entries,[&](const auto& owned) {
            auto& e=*owned;
            if(e.pursuing||e.roadblock)return false;
            const auto& body=e.vehicle.State().body;
            const float x=body[12]-observer[0],z=body[14]-observer[2];
            const float distance=std::hypot(x,z);
            bool inside=distance>(minimumDistance+maximumDistance)*.5f;
            if(!inside&&distance>minimumDistance) {
                const float y=body[13]-observer[1],length=std::sqrt(x*x+y*y+z*z);
                const auto& forward=player.State().body;
                const float dot=(x*forward[8]+y*forward[9]+z*forward[10])/length;
                inside=dot<=.8f&&dot>=-.707f;
            }
            if(!inside)e.respawnRequested=true;
            const bool canRespawn=(e.respawnRequested&&e.age>8)||(inside&&e.age>10);
            if(!inside||!canRespawn)return false;
            if(pendingName.empty())pendingName=e.spawnName;
            pursuitSound->RemoveGroundVoice(reinterpret_cast<std::uintptr_t>(&e));
            ++revision;return true;
        });
    }
    bool inHidingZone=false,hiddenFromCars=false,hiddenFromHelicopters=false;
    float timeInZone=0,hideThreshold=0;
    void UpdateHidingZone(float dt,const car::NativeDrivingVehicle& player) {
        // 4298C0: zone coordinates are (Z,-X), height is the bottom of the body.
        const auto& body=player.State().body;
        const float point[]{body[14],-body[12]};
        const float bottom=body[13]-player.HalfExtents()[1];
        bool found=false;
        hiddenFromCars=false;
        hiddenFromHelicopters=false;
        for(const auto& zone:zones) {
            if(zone.kind!=8 || (zone.height!=0 && std::abs(bottom-zone.height)>=1.25f) || !Contains(zone,point))continue;
            if(!inHidingZone) {
                inHidingZone=true;
                hideThreshold=(!pursuit||pursuitState.Snapshot().cooldownProgress>=.05f)?.05f:99999.f;
            } else if(hideThreshold>999.f)timeInZone=0;
            else timeInZone+=dt;
            // The reference clears elapsed after each accepted row, including overlapping zones.
            dt=0;
            found=true;
            if(timeInZone>hideThreshold) {
                hiddenFromCars|=zone.subject!=ZoneSubject("Heli");
                hiddenFromHelicopters|=zone.subject!=ZoneSubject("Car");
            }
        }
        if(!found){inHidingZone=false;timeInZone=0;}
    }
    bool CanSee(Entry&e,const car::NativeDrivingVehicle&player,const car::DrivingWorld&world)const{
        const auto&a=e.vehicle.State().body;const auto&b=player.State().body;
        if(hiddenFromCars&&e.lostHiddenTarget)return false;
        e.lostHiddenTarget=false;
        const auto lost=[&](){e.lostHiddenTarget=hiddenFromCars;return false;};
        const float distance=Distance(a.data()+12,b.data()+12);if(distance>=detectionRange)return lost();
        if(distance>=nearbyRange){float dot=0;for(unsigned i=0;i<3;++i)dot+=a[8+i]*(b[12+i]-a[12+i])/distance;if(dot<=-.3f)return lost();}
        float ray[8]{a[12],a[13]+.5f,a[14],1,b[12],b[13]+.5f,b[14],1};world::CollisionContact hit{};
        if(world::CheckWorldSegment(*world.scene,0,ray,hit,3))return lost();
        return true;
    }
};
bool NativePolicePopulation::Impl::LoadRoadblockResources(std::string& error) {
    std::ifstream input(platform::BundledAssetPath("manifests/roadblock-props.txt"));
    if(!input){error="cannot open roadblock-props.txt";return false;}
    std::string line;
    while(std::getline(input,line)) {
        if(line.empty()||line[0]=='#')continue;
        std::istringstream row(line);PropResource resource;
        if(!(row>>resource.kind>>std::hex>>resource.key>>resource.name)||resource.kind<2||resource.kind>3){error="invalid roadblock resource";return false;}
        propResources.push_back(std::move(resource));
    }
    return true;
}
bool NativePolicePopulation::Impl::CreateRoadblock(const car::DrivingWorld& world,const car::NativeDrivingVehicle& player,std::string& error) {
    // FindRoadblockSite43DD30 seats the actual subject, advances 250 m,
    // then rejects shortcuts/junctions and segments shorter than 40 m.
    world::WRoadNav nav;world::InlineCookieTrail trail{};
    Navigator(nav,2);nav.cookieTrail=&trail.ring;trail.ring.capacity=32;trail.ring.lastIndex=-1;
    nav.trailEnabled=1;world::WRoadNav::SetPathPolicy(&nav,0);
    const auto& physical=player.State().body;
    world::WRoadNav::InitializeAtPoint(&nav,physical.data()+12,physical.data()+8,0,0);
    if(!nav.field_50)return true;
    const float zero[3]{};nav.Advance(std::bit_cast<unsigned>(250.f),zero,0);
    const auto segments=roads.Segments();const auto at=unsigned(nav.segmentIndex)*22u;
    if(!nav.field_50||at>segments.size()||segments.size()-at<22||(segments[at+10]&3u)||
       Half(segments,at+4)*movement.sampling.road.lengthScale(movement.sampling.road.records.context)<40.f)return true;
    const float width=Distance(nav.firstLaneEdge,nav.secondLaneEdge),reach=width+1.f;
    if(!(width>0))return true;
    const int counts[]{2,2,3,3,4,4,5};
    const int wanted=counts[std::clamp(int(reach*.25f),0,6)]+1;
    const bool spikes=sim::SimulationRandom::Shared().FloatRange(100.f)<policy.Roadblocks().spikesChance;
    auto* layout=cop::RoadblockLayout::Select(reach,wanted,spikes);
    if(!layout)return true;
    Roadblock block;
    std::copy_n(nav.segmentDirection,3,block.direction.begin());
    const float* near=nav.firstLaneEdge;const float* far=nav.secondLaneEdge;
    if(Distance(near,physical.data()+12)>Distance(far,physical.data()+12))std::swap(near,far);
    for(unsigned axis=0;axis<3;++axis)block.position[axis]=near[axis]+(far[axis]-near[axis])*(layout->width/width*.5f);
    const float factor=std::clamp(reach/layout->width,1.f,1.14f);
    car::DrivingMatrix frame;math::Matrix4::BuildDirectionFrame(frame.data(),nav.segmentDirection,nullptr);
    for(const auto& part:layout->parts) {
        if(!part.kind)break;
        float local[]{factor*part.across,0,part.along},offset[3];
        math::TransformVector_401670(local,frame.data(),offset);
        car::DrivingPose pose;
        const float angle=part.angle*6.2831853071795864769f,sine=std::sin(angle),cosine=std::cos(angle);
        const float direction[]{nav.segmentDirection[0]*cosine-nav.segmentDirection[2]*sine,
            nav.segmentDirection[1],nav.segmentDirection[2]*cosine+nav.segmentDirection[0]*sine};
        math::Matrix4::BuildDirectionFrame(pose.transform.data(),direction,nullptr);
        for(unsigned axis=0;axis<3;++axis)pose.transform[12+axis]=block.position[axis]+offset[axis];
        float height=pose.transform[13],normal[]{0,1,0};
        if(world.scene)world::WorldHeightAtPoint(*world.scene,pose.transform.data()+12,&height,normal);
        pose.transform[13]=height;
        if(part.kind==1) {
            const auto before=entries.size();
            // GatherRoadblockCars43E02F acquires the current pursuit model,
            // rather than the ordinary random patrol selection.
            if(const auto* chosen=ChoosePursuitCar(false))pendingName=*chosen;
            if(!Spawn(world,error,false,nullptr,nullptr,&pose))return false;
            if(entries.size()==before)continue;
            auto& cop=*entries.back();cop.roadblock=true;cop.pendingControls={};cop.pendingControls.brake=1;cop.pendingControls.handbrake=1;
            block.cars.push_back(&cop);
        } else {
            const auto resource=std::find_if(propResources.begin(),propResources.end(),[&](const auto& value){return value.kind==unsigned(part.kind);});
            if(resource==propResources.end()){error="roadblock layout has no external prop resource";return false;}
            if(normal[1]<0)for(float& value:normal)value=-value;
            math::Matrix4::BuildDirectionFrame(pose.transform.data(),direction,normal);
            for(unsigned axis=0;axis<3;++axis)pose.transform[12+axis]=block.position[axis]+offset[axis];
            pose.transform[13]=height;
            const unsigned identity=nextPropIdentity++;
            newProps.push_back({identity,resource->key,resource->name,pose.transform,part.kind==3});
            block.props.push_back(identity);if(part.kind==3)++block.spikes;
        }
    }
    if(block.cars.empty()){removedProps.insert(removedProps.end(),block.props.begin(),block.props.end());return true;}
    roadblocks.push_back(std::move(block));return true;
}
bool NativePolicePopulation::Impl::UpdateRoadblocks(float dt,bool managerTick,const car::DrivingWorld& world,
        const car::NativeDrivingVehicle& player,std::string& error) {
    const auto* point=player.State().body.data()+12;
    for(auto& block:roadblocks) {
        const float toBlock[]{block.position[0]-point[0],block.position[1]-point[1],block.position[2]-point[2]};
        const float dot=(block.direction[2]*toBlock[2]+block.direction[1]*toBlock[1])+block.direction[0]*toBlock[0];
        if(!block.passed&&dot<0) {
            // InspectRoadblock439EE0 reports this plane transition once.
            block.passed=true;pursuitState.RecordRoadblockDodge(block.spikes);
        }
        unsigned release=block.spikeHit?3u:(block.passed&&managerTick?1u:0u);
        block.spikeHit=false;
        while(release--&&!block.cars.empty()) {
            const auto nearest=std::min_element(block.cars.begin(),block.cars.end(),[&](auto* a,auto* b){return Distance(a->vehicle.State().body.data()+12,point)<Distance(b->vehicle.State().body.data()+12,point);});
            auto& unit=**nearest;unit.roadblock=false;
            if(!unit.vehicle.IsDestroyed()) {
                unit.pursuing=true;unit.driver.SetPursuitTarget(nullptr);
                const auto& body=unit.vehicle.State();BeginRoadAction(unit,{body.body,body.speed,body.airborne});
                attachmentCountdown=policy.AttachmentDelay(attachedVehicles);++attachedVehicles;
                pursuitState.RecordGroundAttachment(policy.IsSpecialGroundAttachment(unit.spawnName));
            }
            block.cars.erase(nearest);
        }
    }
    std::erase_if(roadblocks,[&](auto& block) {
        if(!block.cars.empty())return false;
        removedProps.insert(removedProps.end(),block.props.begin(),block.props.end());return true;
    });
    roadblockDelay=float(math::Calculation(roadblockDelay)-dt);
    const auto& state=pursuitState.Snapshot();const auto& tuning=policy.Roadblocks();
    if(!managerTick||state.phase!=NativePursuitPhase::Pursuit||state.duration<tuning.minimumDelay||roadblockDelay>=0||
       std::any_of(roadblocks.begin(),roadblocks.end(),[](const auto& block){return !block.passed;}))return true;
    // RequestRoadblock419500 consumes 8..12 seconds before its chance
    // roll and returns the previous ready byte, rather than the new one.
    const bool previousReady=roadblockReady;
    roadblockDelay=8.f+sim::SimulationRandom::Shared().FloatRange(4.f);
    float chance=tuning.chance;
    if(state.timeSinceSeen>=7&&tuning.maximumDistance>0)
        chance=std::bit_cast<float>(RoadblockDistanceChance(Distance(lastKnown.data(),point),tuning.maximumDistance,tuning.distanceScale));
    roadblockReady=sim::SimulationRandom::Shared().FloatRange(100.f)<chance;
    return !previousReady||CreateRoadblock(world,player,error);
}
std::vector<NativeRoadblockProp> NativePolicePopulation::TakeRoadblockProps(){return std::exchange(impl_->newProps,{});}
std::vector<unsigned> NativePolicePopulation::TakeRemovedRoadblockProps(){return std::exchange(impl_->removedProps,{});}
void NativePolicePopulation::ReportSpikeHit(unsigned identity) {
    // IPursuit::SpikesHit40AFC0 sends up to three real roadblock units to
    // the subject, after the tyre event supplied the contacted strip owner.
    for(auto& block:impl_->roadblocks)
        if(std::find(block.props.begin(),block.props.end(),identity)!=block.props.end())block.spikeHit=true;
}


NativePolicePopulation::NativePolicePopulation():impl_(std::make_unique<Impl>(this)){}
NativePolicePopulation::~NativePolicePopulation()=default;
void NativePolicePopulation::ResolveHelicopterContacts(std::span<car::NativeDrivingVehicle* const> cars,
                                                      const car::NativeDrivingVehicle* player) {
    impl_->helicopter.ResolveContacts(cars,player);
}
const NativePoliceHelicopterState& NativePolicePopulation::Helicopter() const {return impl_->helicopter.State();}
bool NativePolicePopulation::GroundModelEligible(unsigned key)const {
    if(key==nfs::HashString("copheli"))return false;
    const auto choices=impl_->policy.Cars();
    return std::any_of(choices.begin(),choices.end(),[&](const auto& choice){
        return choice.weight && nfs::HashString(choice.name.c_str())==key;
    });
}
bool NativePolicePopulation::GroundRoster(std::vector<frontend::native::NativePlayerCarRide>& rides,std::string& error)const {
    rides.clear();
    for(const auto& choice:impl_->policy.Cars()){
        if(!choice.weight || nfs::HashString(choice.name.c_str())==nfs::HashString("copheli"))continue;
        if(!impl_->ResolveRide(choice.name,rides.emplace_back(),error))return false;
    }
    return true;
}
void NativePolicePopulation::SetEpicPursuit(bool enabled){impl_->epicPursuit=enabled;}
void NativePolicePopulation::RequestPursuit(){
    auto& s=*impl_;s.pursuitRequested=true;s.refreshCountdown=0;
    s.pendingName.clear();
}
bool NativePolicePopulation::LeaveRace(std::string& error) {
    return impl_->policy.LeaveRace(error);
}
bool NativePolicePopulation::Initialize(const std::filesystem::path&root,const frontend::native::NativePlayerCarRide&ride,std::string&error,unsigned careerBin,float maximumHeat,bool raceLevels){
    auto next=std::make_unique<Impl>(this);next->root=root;next->candidates.fill(-1);
    // VehicleSpec::SelectPlayer floors the garage value before setting the live perpetrator heat.
    const float heat=ride.hasCareerHeat?std::max(ride.heat,1.f):1.f;
    if(!next->policy.Initialize(root,heat,error,careerBin,maximumHeat,raceLevels)||!next->circles.Initialize(root,error)||!next->attributes.image.Load(root/"GLOBAL/attributes.bin","db",error)||!next->parts.Load(root,error)||!next->roads.LoadFromRoot(root,error))return false;
    if(!next->helicopter.Initialize(root,next->attributes,next->roads.TrackChunks(),error))return false;
    next->movement=next->roads.Navigation();next->movement.updateTrail=UpdateNativeRaceTrail;
    next->search={next->roads.Search(),[](const world::WRoadNav&n,int segment){return NativeRaceTrailContains(const_cast<world::WRoadNav&>(n),unsigned(segment),true);},nullptr};
    next->detectionRange=next->policy.DetectionRange();next->nearbyRange=next->policy.NearbyRange();
    const auto bytes=next->roads.TrackChunks();std::function<bool(Bytes,unsigned)>scan=[&](Bytes b,unsigned depth){if(depth>12)return false;for(std::size_t p=0;p<b.size();){if(b.size()-p<8||Word(b,p+4)>b.size()-p-8)return false;const auto id=Word(b,p),size=Word(b,p+4);auto payload=b.subspan(p+8,size);
        if(id==0x3414au)for(std::size_t q=0;q<payload.size();){const auto stride=Half(payload,q+0x42),count=Half(payload,q+0x40);if(stride<0x44||stride>payload.size()-q||count>(stride-0x44)/8)return false;
            const auto kind=Word(payload,q);
            if((kind==13||kind==8)&&count>=3){Zone z{kind,Word(payload,q+0x30),Number(payload,q+0x14),{}};for(unsigned i=0;i<count;++i)z.points.push_back({Number(payload,q+0x44+i*8),Number(payload,q+0x48+i*8)});next->zones.push_back(std::move(z));}q+=stride;}
        if((id&0x80000000u)&&!scan(payload,depth+1))return false;
        p+=8+size;}return true;};
    if(!scan(bytes,0)){error="invalid police spawn exclusion zones";return false;}
    audio::NativePursuitSoundTuning soundTuning;
    if(!audio::NativePursuitSoundTuning::Read(next->attributes.image,soundTuning,error))return false;
    next->pursuitSound.emplace(soundTuning);
    if(const auto* sound=next->attributes.image.Find(0xbc683501u,0xeec2271au)) {
        next->dispatchIntensityHeat=static_cast<signed char>(next->attributes.image.bytes[sound->base+0xb0]);
        next->dispatchIntensitySeconds=std::bit_cast<float>(next->attributes.image.Word(sound->base+0x94));
    }
    if(!next->LoadRoadblockResources(error))return false;
    next->BindRuntime();next->playerRoad.Bind(next->movement);
    next->Navigator(next->playerDrivingNavigation,0);
    next->playerDrivingTrail.ring.capacity=32;
    next->playerDrivingTrail.ring.lastIndex=-1;
    next->playerDrivingNavigation.cookieTrail=&next->playerDrivingTrail.ring;
    next->playerDrivingNavigation.trailEnabled=1;
    impl_=std::move(next);error.clear();return true;
}
bool NativePolicePopulation::BeginAuthoredPursuit(
        std::span<const NativePoliceSpawn> roster,std::string& error) {
    auto& s=*impl_;
    if(roster.empty()||!s.entries.empty()||!s.authoredRequests.empty()||s.pursuit) {
        error="authored pursuit queue requires an empty population and nonempty roster";return false;
    }
    // Validate before publishing a pending queue. No partially accepted roster.
    frontend::native::NativePlayerCarRide ride;
    for(const auto& cop:roster) {
        if(nfs::HashString(cop.vehicleName.c_str())==nfs::HashString("copheli")) {
            error="authored ground pursuit queue cannot acquire a helicopter";return false;
        }
        if(!s.ResolveRide(cop.vehicleName,ride,error))return false;
    }
    s.authoredRequests.assign(roster.begin(),roster.end());
    s.authoredCache.clear();s.authoredPreparation=nullptr;
    s.pendingName.clear();s.refreshCountdown=0;s.managerProgress=-0.0f;
    error.clear();return true;
}
bool NativePolicePopulation::AuthoredPursuitPending()const {
    return !impl_->authoredRequests.empty();
}
const frontend::native::NativePlayerCarRide* NativePolicePopulation::PendingAuthoredPursuitRide()const {
    auto& s=*impl_;
    if(!s.authoredPreparation) {
        for(const auto& cached:s.authoredCache)if(!cached->sceneReady) {
            s.authoredPreparation=cached.get();break;
        }
    }
    return s.authoredPreparation?&s.authoredPreparation->ride:nullptr;
}
void NativePolicePopulation::CompleteAuthoredPursuitVehicle() {
    auto& s=*impl_;
    if(s.authoredPreparation) {
        s.authoredPreparation->sceneReady=true;
        s.authoredPreparation=nullptr;
    }
}
bool NativePolicePopulation::StepAuthoredPursuit(float dt,float unscaledStep,
        const car::DrivingWorld& world,const car::NativeDrivingVehicle& player,std::string& error) {
    auto& s=*impl_;
    if(s.authoredRequests.empty()){error.clear();return true;}
    if(!(dt>0)||!std::isfinite(dt)||!(unscaledStep>0)||!std::isfinite(unscaledStep)||
       !world.scene||!world.collision) {
        error="invalid authored police preparation context";return false;
    }
    const float elapsed=s.AdvanceManagerClock(dt,unscaledStep);
    if(!(elapsed>0)){error.clear();return true;}
    s.refreshCountdown=float(math::Calculation(s.refreshCountdown)-elapsed);
    if(!NativePursuitPolicy::CanStart(false,s.refreshCountdown,false,false,false,0)) {
        error.clear();return true;
    }
    // SpawnRequestPass42E8D0 offers EVERY node once per callback. A newly
    // acquired vehicle stays inactive in the cache while6691D0 is busy.
    for(std::size_t index=0;index<s.authoredRequests.size();) {
        const auto& request=s.authoredRequests[index];
        const auto key=nfs::HashString(request.vehicleName.c_str());
        auto cached=std::find_if(s.authoredCache.begin(),s.authoredCache.end(),[&](const auto& entry){
            return nfs::HashString(entry->spawnName.c_str())==key;
        });
        if(cached==s.authoredCache.end()) {
            auto entry=std::make_unique<Impl::Entry>();entry->spawnName=request.vehicleName;
            if(!s.ResolveRide(request.vehicleName,entry->ride,error)||
               !entry->vehicle.Initialize(s.root,entry->ride.physicsKey,request.pose,error,
                   entry->ride.modelName,{},false,car::DrivingSuspension::Simple))return false;
            entry->acquiredVehicle=true;entry->acquisitionPose=request.pose;
            s.authoredCache.push_back(std::move(entry));
            // Scene resources are published by the session after this step.
            // No elapsed-time substitute for actual resource readiness.
            ++index;continue;
        }
        if(!(*cached)->sceneReady||(*cached)->vehicle.GameBreakerRejected(2)) {
            ++index;continue;
        }
        const auto before=s.entries.size();s.pendingName=request.vehicleName;
        if(!s.Spawn(world,error,true,nullptr,nullptr,&request.pose,&*cached))return false;
        if(s.entries.size()==before){++index;continue;}
        s.authoredCache.erase(cached);
        s.authoredRequests.erase(s.authoredRequests.begin()+index);
        if(!s.pursuit) {
            s.StartPursuit();s.pursuit=true;
            std::copy_n(player.State().body.data()+12,3,s.lastKnown.begin());
            std::copy_n(player.State().body.data()+8,3,s.lastHeading.begin());
        }
    }
    error.clear();return true;
}
bool NativePolicePopulation::StartAuthoredPursuit(const car::DrivingWorld& world,
        std::span<const NativePoliceSpawn> roster,const car::NativeDrivingVehicle& player,std::string& error){
    auto& s=*impl_;
    for(const auto& cop:roster){
        const auto before=s.entries.size();s.pendingName=cop.vehicleName;
        if(!s.Spawn(world,error,true,nullptr,nullptr,&cop.pose))return false;
        if(s.entries.size()==before){error="cannot place authored challenge cop: "+cop.vehicleName;return false;}
    }
    if(s.entries.empty()){error="authored pursuit has no physical cop";return false;}
    s.StartPursuit();s.pursuit=true;
    std::copy_n(player.State().body.data()+12,3,s.lastKnown.begin());
    std::copy_n(player.State().body.data()+8,3,s.lastHeading.begin());
    error.clear();return true;
}
bool NativePolicePopulation::Step(float dt,const car::DrivingWorld&world,const car::NativeDrivingVehicle&player,const NativeTrafficPopulation&traffic,std::string&error,
        bool newRenderedFrame, float unscaledStep, bool kindFourCinematic){
    auto&s=*impl_;if(!(dt>0)||!std::isfinite(dt)||!world.scene||!world.collision){error="invalid police simulation context";return false;}
    if (!(unscaledStep > 0) || !std::isfinite(unscaledStep)) {
        error = "invalid police task step";
        return false;
    }
    // SimSystem6F6CF0 carries the previous rendered frame's scaled time.
    // TaskFrameClock keeps its unscaled cadence independently of Speedbreaker.
    const float frameElapsed = newRenderedFrame ? s.taskFrameElapsed : 0;
    s.taskFrameClock.Advance(newRenderedFrame, unscaledStep);
    s.taskFrameElapsed = float(math::Calculation(newRenderedFrame ? 0 : s.taskFrameElapsed) + dt);
    s.UpdateHidingZone(dt,player);
    if(!s.observed)std::copy_n(player.State().body.data()+12,3,s.observer.begin());
    s.shift=player.State().velocity;s.playerRoad.AdvanceTime(dt);
    s.playerDrivingNavigation.field_88=player.HalfExtents()[0];
    UpdateNativeHumanDrivingNavigation(s.playerDrivingNavigation,
        {player.State().body,player.State().speed,player.State().airborne});
    if(s.lastOffenceAge<1)s.lastOffenceAge+=dt;
    if(!s.pursuit&&s.lastOffenceAge>=1)s.pendingInfractions=0;
    const float managerElapsed=s.AdvanceManagerClock(dt,unscaledStep);
    const bool managerTick=managerElapsed>0;
    // OnTask43EF00 publishes the rounded countdown before its manager phases.
    if(managerTick)s.refreshCountdown=float(math::Calculation(s.refreshCountdown)-managerElapsed);
    s.Obstacles(player,traffic);
    if(s.pursuitRequested){
        if(!s.pursuit){
            const auto before=s.entries.size();
            if(!s.Spawn(world,error,true,&player))return false;
            // A failed physical placement keeps the original request pending.
            if(s.entries.size()==before)return true;
            s.StartPursuit();
            s.pursuitState.ReportInfraction(s.pendingInfractions);s.pendingInfractions=0;
            std::copy_n(player.State().body.data()+12,3,s.lastKnown.begin());
            std::copy_n(player.State().body.data()+8,3,s.lastHeading.begin());
            s.pursuit=true;
        }
        s.pursuitRequested=false;
    }
    const bool ready=NativePursuitPolicy::CanStart(false,s.refreshCountdown,false,false,false,0);
    if(managerTick){
        s.ApplyBreakerZones();
        // UpdatePatrols4314C0 -> SpawnPatrol430D90 does not ask
        // CanStartPursuit410E20; its initial60 countdown gates pursuit only.
        if(!s.pursuit&&int(s.entries.size())<s.policy.PatrolCount()&&!s.Spawn(world,error))return false;
        // SurveyPursuitVehicles43E8D0 polls IsDestroyed688170, then detaches
        // the real member. OnDetached42B550 calls IncNumCopsDestroyed418F30
        // only for that attached destroyed unit; polling again cannot recount.
        for(auto& owned:s.entries) {
            auto& entry=*owned;
            if(entry.destroyedReported || !entry.vehicle.IsDestroyed())continue;
            if(!entry.pursuing && !entry.destroyedDetachPending && !entry.roadblock)continue;
            s.pursuitState.RecordDestroyedCop(
                s.policy.DestroyedCopPoints(entry.vehicle.Attributes()),
                s.policy.Timers().destroyedCopBonusTime);
            entry.pursuing=false;
            entry.destroyedDetachPending=false;
            entry.destroyedReported=true;
            entry.driver.SetPursuitTarget(nullptr);
        }
        s.RetirePatrols(player);
    }
    for(auto&owned:s.entries){auto&e=*owned;auto&nav=e.navigation;
        // CheckForPursuit429EF0: a visible high-heat subject is wanted even
        // without a new offence. The ordinary speeding threshold is 891694.
        if(!e.roadblock&&!e.vehicle.IsDestroyed()&&!e.pursuing&&ready&&(s.call911Time>0||int(s.policy.Heat())>=4||player.State().speed>=29.056772f||s.lastOffenceAge<1)&&s.CanSee(e,player,world)){
            if(!s.pursuit){s.pendingName.clear();s.attachedVehicles=0;s.attachmentCountdown=0;s.StartPursuit();s.pursuitState.ReportInfraction(s.pendingInfractions);s.pendingInfractions=0;std::copy_n(player.State().body.data()+12,3,s.lastKnown.begin());std::copy_n(player.State().body.data()+8,3,s.lastHeading.begin());}
            s.attachmentCountdown=s.policy.AttachmentDelay(s.attachedVehicles);++s.attachedVehicles;
            s.pursuitState.RecordGroundAttachment(s.policy.IsSpecialGroundAttachment(e.spawnName));
            e.pursuing=true;s.pursuit=true;nav.navigationMode=2;world::WRoadNav::SetPathPolicy(&nav,1);nav.laneType=0;e.pathRequested=false;
        }
    }
    s.helicopter.BeginFrame(dt,&world);
    if(s.pursuit){
        if(s.pursuitState.Snapshot().phase==NativePursuitPhase::Pursuit){
            if(!s.policy.AdvanceHeat(dt,error))return false;
            s.pursuitState.ObserveHeat(s.policy.Heat());
            s.detectionRange=s.policy.DetectionRange();s.nearbyRange=s.policy.NearbyRange();
        }
        // InitializePursuitGoal clears the countdown; AttachGroundVehicle
        // sets it from9BF0F433 for the first three attachments, then level+80.
        // AICopManager43EB7C also enforces its native eight-car manager cap.
        s.attachmentCountdown=float(math::Calculation(s.attachmentCountdown)-dt);
        s.helicopterCountdown=float(math::Calculation(s.helicopterCountdown)-dt);
        const unsigned pursuing=unsigned(std::count_if(s.entries.begin(),s.entries.end(),[](const auto& e){return e->pursuing;}));
        if(managerTick && s.pursuitState.Snapshot().phase==NativePursuitPhase::Pursuit &&
           s.pursuitState.Snapshot().timeSinceSeen<7 && s.attachmentCountdown<0 &&
           pursuing<8u && s.entries.size()<8 &&
           !s.Spawn(world,error,true,nullptr,&player))return false;
        // 43EB7C still asks for air support during cooldown. Preserve the
        // existing ordinary-ground path while allowing the separate request.
        if(managerTick && s.pursuitState.Snapshot().phase==NativePursuitPhase::Cooldown &&
           s.attachmentCountdown<0 && pursuing<8u &&
           s.entries.size()<8 && s.pendingName.empty()) {
            const auto* requested=s.ChoosePursuitCar();
            if(requested && nfs::HashString(requested->c_str())==nfs::HashString("copheli")) {
                s.pendingName=*requested;
                if(!s.Spawn(world,error,true,nullptr,&player))return false;
            }
        }
        float flat=std::numeric_limits<float>::max(),nearest=flat,closestSightingAge=flat;
        for(const auto&owned:s.entries){auto&e=*owned;if(!e.pursuing)continue;
            // 42AC90 offers the current target every quarter-second. A positive
            // response dates the last sighting a quarter-second into the future.
            const math::Calculation clock=math::Calculation(e.visibilityClock)+dt;
            e.lastSightingAge=float(math::Calculation(e.lastSightingAge)+dt);
            if(clock>=.25f) {
                e.visibilityClock=float(clock-.25f);
                if(s.CanSee(e,player,world))e.lastSightingAge=-.25f;
            } else e.visibilityClock=float(clock);
            closestSightingAge=std::min(closestSightingAge,e.lastSightingAge);
            const auto&a=e.vehicle.State().body;const auto&b=player.State().body;
            nearest=std::min(nearest,std::hypot(a[12]-b[12],a[13]-b[13],a[14]-b[14]));
            if(std::abs(a[13]-b[13])<1.5f)flat=std::min(flat,std::hypot(a[12]-b[12],a[14]-b[14]));
        }
        if(s.helicopter.State().active&&!s.helicopter.State().exiting) {
            s.helicopter.ObserveTarget(dt,player.State(),s.hiddenFromHelicopters,s.helicopterTunnel,
                s.policy.Helicopter().sightRange,*world.scene);
            closestSightingAge=std::min(closestSightingAge,s.helicopter.LastSightingAge());
            const auto& a=s.helicopter.State().pose;const auto& b=player.State().body;
            nearest=std::min(nearest,Distance(a.data()+12,b.data()+12));
            if(std::abs(a[13]-b[13])<1.5f)flat=std::min(flat,std::hypot(a[12]-b[12],a[14]-b[14]));
        }
        // 4447F8 retains the known position for seven seconds, then search
        // follows that recorded position until a physical cop sees the target.
        if(std::min(closestSightingAge,s.pursuitState.Snapshot().timeSinceSeen+dt)<7){std::copy_n(player.State().body.data()+12,3,s.lastKnown.begin());std::copy_n(player.State().body.data()+8,3,s.lastHeading.begin());}
        // AIVehicleHuman::ReportObservedInfraction / IsOnLegalRoad76FE90.
        // The pursuit query is distance to its nearest physical cop.
        if(nearest<25 && s.pursuitState.Snapshot().timeSinceSeen<7 &&
           (s.pursuitState.Snapshot().phase==NativePursuitPhase::Pursuit ||
            s.pursuitState.Snapshot().phase==NativePursuitPhase::Cooldown)) {
            const auto& state=player.State();
            s.playerRoad.Update(state.body.data()+12,state.body.data()+8,state.velocity.data());
            if(!s.playerRoad.IsOnLegalRoad())s.pursuitState.ReportInfraction(0x80);
        }
        s.nearestPursuitVehicle=nearest;
        const auto previousPhase=s.pursuitState.Snapshot().phase;
        // AIPursuit::UpdateTask epic branch holds timeSinceSeen at zero:
        // the final bridge escape cannot be replaced with ordinary cooldown.
        // UpdateTaskBust samples NIS slot64/6FD200 from the live kind4 owner.
        s.pursuitState.Step(dt,s.policy.Timers(),s.epicPursuit?0.f:closestSightingAge,flat,player.State().speed,nearest,player.PenetrationSourceWord()==1,kindFourCinematic,
            s.hiddenFromCars||s.hiddenFromHelicopters?s.policy.Timers().hiddenRate:0.f);
        const auto phase=s.pursuitState.Snapshot().phase;
        if(previousPhase!=phase)s.helicopterCooldownOffer=phase==NativePursuitPhase::Cooldown;
        if(s.pursuitState.Snapshot().phase==NativePursuitPhase::Evaded){
            s.pursuit=false;
            for(auto&owned:s.entries){auto&e=*owned;e.pursuing=false;e.visibilityClock=.25f;e.lastSightingAge=.25f;s.Navigator(e.navigation);e.navigation.field_54=0;e.navigation.laneType=1;e.navigation.cookieTrail=&e.trail.ring;e.navigation.trailEnabled=1;
                world::WRoadNav::InitializeAtPoint(&e.navigation,e.vehicle.State().body.data()+12,e.vehicle.State().body.data()+8,0,1);e.pathRequested=false;}
        }
    }
    if(s.helicopter.State().active) {
        const auto phase=s.pursuitState.Snapshot().phase;
        if(!s.pursuit||phase==NativePursuitPhase::Evaded||phase==NativePursuitPhase::Busted)s.helicopter.RequestExit();
        const auto actionStep=s.helicopterClock.Advance(dt,static_cast<unsigned>(std::lround(1.0f/unscaledStep)));
        if(actionStep>0)s.helicopter.UpdateCommands(actionStep,player.State(),
            s.pursuitState.Snapshot().timeSinceSeen<7,s.policy.Helicopter().attackAvailable,
            s.lastKnown.data(),s.policy.Roadblocks().maximumDistance);
        if(!s.helicopter.EndFrame(dt,actionStep>0,s.observed?s.observer.data():nullptr,
            s.helicopterCameraReady?s.cameraDirection.data():nullptr,error))return false;
        if(!s.helicopter.State().active) {
            s.helicopterCountdown=s.policy.Helicopter().retryDelay;
            if(s.helicopterTrace)LogInfo("Native helicopter finished: reason=departure retry=%.6f",
                double(s.helicopterCountdown));
        }
    }
    s.UpdateSound(player.State());
    if(!s.UpdateRoadblocks(dt,managerTick,world,player,error))return false;
    std::vector<NativeCircleParticipant> participants;
    for(auto& owned:s.entries)if(owned->pursuing&&!owned->vehicle.IsDestroyed())participants.push_back({&owned->approach,&owned->vehicle});
    if(!participants.empty()) {
        if(!s.playerPerformanceReady){if(!s.playerPerformance.Initialize(player.Attributes(),error))return false;s.playerPerformanceReady=true;}
        const auto& body=player.State();s.playerRoad.Update(body.body.data()+12,body.body.data()+8,body.velocity.data());
        if(!s.circles.ReadLevel(s.policy.LevelKey(),error))return false;
    }
    std::vector<car::NativeDrivingVehicle*> separationCars{const_cast<car::NativeDrivingVehicle*>(&player)};
    const_cast<NativeTrafficPopulation&>(traffic).AppendVehicles(separationCars);
    for(auto& owned:s.entries)separationCars.push_back(&owned->vehicle);
    for(auto&owned:s.entries){auto&e=*owned;const auto&state=e.vehicle.State();auto&nav=e.navigation;
        e.pursuitTarget=e.pursuing?&player:nullptr;
        if(e.roadblock) {
            car::DrivingControls hold;hold.brake=hold.handbrake=1;
            e.vehicle.Step(dt,hold,world);e.age=float(math::Calculation(e.age)+dt);continue;
        }
        e.roadSeats.AdvanceTime(dt);
        if(!e.pursuing){e.driver.SetPursuitTarget(nullptr);e.roadActionActive=false;}
        NativeRaceDriverBody observed{state.body,state.speed,state.airborne};
        const float along=state.velocity[0]*state.body[8]+state.velocity[1]*state.body[9]+state.velocity[2]*state.body[10];observed.signedSpeed=along<0?-state.speed:state.speed;
        if(e.pursuing && e.age==0)e.approach.ObservePaths(e.vehicle,player,nav,world);
        // The spawning task has already passed the vehicle task's queue
        // priority. The newly linked task first participates on the next walk.
        const float actionStep=e.taskRegistered?
            e.actionClock.Advance(dt,static_cast<unsigned>(std::lround(1.0f/unscaledStep))):0;
        e.taskRegistered=true;
        if(s.observed)e.vehicle.SetDamageObserver(s.observer.data());
        if(e.vehicle.IsDestroyed()) {
            if(actionStep>0) {
                // TooDamaged406770 uses IsDestroyed688170. Its Start411570
                // calls IPursuitAI.slot20 -> EndPursuit409820, not a reward.
                e.destroyedDetachPending=e.destroyedDetachPending || e.pursuing;
                e.pursuing=false;
                e.tooDamaged=true;
                e.directAction=false;
                e.roadActionActive=false;
                e.controlsReady=true;
                // Update4067A0 always neutralizes five input channels.
                // Its conditional slowdown needs the original shock owner.
                e.pendingControls={};
                e.copElapsed=float(math::Calculation(e.copElapsed)+actionStep);
            }
            if(e.tooDamaged)continue;
        }
        NativeRaceDriverTarget target=e.actionTarget;
        bool pullBrake=e.actionPullBrake,directTarget=e.directAction;
        if(actionStep>0) {
            // CopCar431EF0 publishes415080 on its task clock before the
            // following Goal::ChooseAction. Physical substeps retain those
            // gates until the next task, rather than resampling a newer pose.
            if(e.pursuing)e.approach.ObservePaths(e.vehicle,player,nav,world);
            e.controlsReady = true;
            target={};
            pullBrake=false;
            directTarget=false;
            if(e.pursuing){
                // CopCar431FD3..431FE0 publishes the persistent time since reset.
                e.approach.SetSpawnElapsed(e.copElapsed);
                e.tuning.maximumSpeed=e.vehicle.Parameters().maxSpeed;
                const bool offroad=e.approach.UpdateOffroad(actionStep,e.vehicle,player,s.playerPerformance,nav,s.playerRoad,s.policy.Heat(),
                    s.circles.ReactionDelay(),world,separationCars,target,e.tuning.maximumSpeed,s.pursuitState.Snapshot().timeSinceSeen<7);
                const bool ram=e.approach.Update(actionStep,e.vehicle,player,s.playerPerformance,
                    s.circles.PullWeight(),separationCars,target,e.tuning.maximumSpeed,pullBrake,e.approach.DirectAvailable() && s.pursuitState.Snapshot().timeSinceSeen<7);
                directTarget=offroad||ram;
                if(directTarget){e.driver.SetPursuitTarget(nullptr);e.roadActionActive=false;}
                if(!directTarget){
                    if(!e.roadActionActive){
                        s.BeginRoadAction(e, observed);
                        // ResetDriveToNavigation422610 calls415080 after the
                        // reseat, before Race advances its look-ahead again.
                        e.approach.ObservePaths(e.vehicle,player,nav,world);
                    }
                    const auto& subject=player.State();
                    s.playerRoad.UpdateLookAhead(subject.body.data()+12,subject.body.data()+8,subject.velocity.data());
                    e.roadSeats.Update(state.body.data()+12,state.body.data()+8,state.velocity.data());
                    NativeRacePursuitTarget pursuitTarget;
                    pursuitTarget.navigation=&nav;
                    std::copy_n(subject.body.data()+12,3,pursuitTarget.position.begin());
                    pursuitTarget.goal=s.pursuitState.Snapshot().timeSinceSeen<7?s.playerRoad.LookAhead():s.lastKnown;
                    // GetPotentialSpeed4141D0 reads the target's drive-to-nav
                    // (slot48/root70), independently of CurrentRoad442A70.
                    std::copy_n(s.playerDrivingNavigation.position,3,pursuitTarget.leader.begin());
                    // IAIVehicle slotB8 is GetFutureRoad442A90, not drive-to-nav.
                    std::copy_n(e.roadSeats.FutureRoad().position,3,pursuitTarget.turn.begin());
                    pursuitTarget.speed=subject.speed;
                    e.driver.SetPursuitTarget(&pursuitTarget);
                    // SelectPursuitPath428720 seeks the target driver's look-ahead,
                    // without the target's heading constraint used by race paths.
                    // Searches complete synchronously here; original IsFinding
                    // therefore admits the next pursuit seek on each action.
                    world::WRoadNav::FindPathNow(&nav,pursuitTarget.goal.data(),nullptr,nullptr);
                    e.pathTarget=pursuitTarget.goal;e.pathRequested=true;
                    RecoverNativeRaceRoadPath(nav,state.body.data()+12,state.body.data()+8,e.driver.LookAhead());
                    if(!e.driver.Navigate(nav,observed,target,error)){std::copy_n(state.body.data()+12,3,target.position.begin());target.stopped=true;error.clear();}
                }
                if(s.pursuitState.Snapshot().phase==NativePursuitPhase::Busted)target.stopped=true;
            }else{const float heading[3]{};AdvanceNativeRaceLookAhead(nav,state.body.data()+12,heading,10+20*std::clamp(state.speed/25,0.f,1.f)+state.speed*actionStep);std::copy_n(nav.position,3,target.position.begin());target.curvature=NativeRaceTrailCurvature(nav,state.body.data()+12,state.body.data()+8);target.navigationStopped=nav.field_2c0;
                // AIActionTraffic's original default street/highway limits.
                world::RoadLaneProfile*profiles[2];const auto*segment=s.roads.Segments().data()+unsigned(nav.segmentIndex)*22;world::ResolveRoadProfiles(s.movement.sampling.road,segment,profiles);unsigned lanes=0;
                for(auto*p:profiles){unsigned count=0;for(unsigned i=0;i<p->count;++i)if((Word(Bytes(reinterpret_cast<const unsigned char*>(p),64),4+i*4)&15)==1)++count;lanes=std::max(lanes,count);}
                e.tuning.maximumSpeed=lanes>=4?std::bit_cast<float>(0x41c4b176u):std::bit_cast<float>(0x417a5639u);
            }
            e.directAction=directTarget;
            e.actionTarget=target;
            e.actionPullBrake=pullBrake;
            e.copElapsed = float(math::Calculation(e.copElapsed) + actionStep);
        }
        if(e.pursuing&&s.pursuitState.Snapshot().phase==NativePursuitPhase::Busted)target.stopped=true;
        // StartRam may publish a new physical velocity during this decision.
        observed={state.body,state.speed,state.airborne};
        const float currentAlong=state.velocity[0]*state.body[8]+state.velocity[1]*state.body[9]+state.velocity[2]*state.body[10];
        observed.signedSpeed=currentAlong<0?-state.speed:state.speed;
        e.tuning.potentialAcceleration=e.performance.Acceleration(std::max(state.speed,e.driver.SpeedLimit()));
        NativeRaceDriverInput input{};
        if(e.controlsReady) {
            input=directTarget?e.driver.DriveTarget(dt,observed,target,e.tuning.maximumSpeed,e.tuning,e.vehicle,actionStep):
                               e.driver.Update(dt,observed,target,e.tuning,e.vehicle,actionStep);
        }
        e.driver.ResetRecoveredNavigation(nav);
        car::DrivingControls controls;controls.throttle=input.throttle;controls.brake=input.brake;controls.handbrake=input.handbrake;controls.steering=input.steer;
        if(pullBrake){controls.throttle=0;controls.brake=1;controls.handbrake=1;controls.steering=0;e.vehicle.SetDriveGear(0);}
        e.pendingControls = controls;
    }
    // TaskQueue6ECE50 runs the CopCar task before AIPursuit443BA0. The
    // latter may construct a new goal and seed velocity before dynamics,
    // without also updating that newly activated action in the same callback.
    if(!participants.empty() && s.formationClock.Advance(frameElapsed,s.taskFrameClock.elapsed)>0) {
        for(auto& owned:s.entries)if(owned->pursuing) {
            owned->approach.SetSpawnElapsed(owned->copElapsed);
            owned->approach.PrepareGoalContext(owned->vehicle,player,s.playerPerformance);
        }
        if(!s.circles.Update(s.policy.LevelKey(),player,s.pursuitState.Snapshot().timeSinceSeen<7,
                participants,error,&s.playerRoad.Road()))return false;
    }
    for(auto& owned:s.entries) {
        auto& e = *owned;
        e.vehicle.Step(dt,e.pendingControls,world);
        e.offscreen=e.visible?0:e.offscreen+dt;
        s.UpdateSiren(e);
        e.age+=dt;
    }
    error.clear();return true;
}
void NativePolicePopulation::ObserveView(const float*eye,const camera::CameraFrame* frame,bool tunnelStrict){
    impl_->helicopterTunnel=tunnelStrict;
    if(frame) {
        // CameraAnchor +50 uses (Z,-X,Y), matching AvoidCamera417790.
        float native[3];std::memcpy(native,reinterpret_cast<const unsigned char*>(frame)+0x50,12);
        impl_->cameraDirection={-native[1],native[2],native[0]};impl_->helicopterCameraReady=true;
    }std::copy_n(eye,3,impl_->observer.begin());impl_->observed=true;}
void NativePolicePopulation::ObserveVisibility(unsigned i,bool visible){impl_->entries.at(i)->visible=visible;}
void NativePolicePopulation::AppendVehicles(std::vector<car::NativeDrivingVehicle*>&out){for(auto&e:impl_->entries)out.push_back(&e->vehicle);}
unsigned NativePolicePopulation::Count()const{return unsigned(impl_->entries.size());}
unsigned NativePolicePopulation::Revision()const{return impl_->revision;}
bool NativePolicePopulation::IsPursuing(unsigned index)const{return impl_->entries.at(index)->pursuing;}
int NativePolicePopulation::SirenMarker(unsigned index)const{return impl_->entries.at(index)->sirenMarker;}
float NativePolicePopulation::SirenLevel(unsigned index)const{return impl_->entries.at(index)->lastSightingAge;}
audio::NativePoliceDispatchInput NativePolicePopulation::DispatchSpeechInput(const car::DrivingState& player) {
    audio::NativePoliceDispatchInput result{};if(!impl_)return result;auto& s=*impl_;
    result.heat=s.policy.Heat();result.countdown=s.refreshCountdown;
    result.phase=PursuitSoundPhase();
    std::copy_n(player.body.data()+8,3,result.heading.begin());
    world::WRoadNav road{};s.Navigator(road);
    if(world::WRoadNav::InitializeAtPoint(&road,player.body.data()+12,player.body.data()+8,0,0)) {
        const auto segments=s.roads.Segments(),roads=s.roads.Roads();
        const unsigned at=unsigned(road.segmentIndex)*22;
        if(at+8<=segments.size()) {
            std::int16_t id;std::memcpy(&id,segments.data()+at+6,2);
            if(id>=0&&unsigned(id)*8+8<=roads.size()){std::uint16_t street;std::memcpy(&street,roads.data()+unsigned(id)*8+6,2);result.street=street;}
        }
    }
    // Report's phase2 has no active player pursuit; SoundAI elapsed140 is-1.
    result.highIntensity=math::IntegerConversion::ToInt32(result.heat)>=s.dispatchIntensityHeat ||
        -1.f>=s.dispatchIntensitySeconds;
    return result;
}
bool NativePolicePopulation::DispatchSpeechStatus(unsigned id) {
    if(id!=0x66||!impl_)return false;auto& s=*impl_;
    const auto* level=s.attributes.image.Find(0x551e22b3u,s.policy.LevelKey());
    if(!level)return false;
    const float seconds=std::bit_cast<float>(s.attributes.Number(*level,0x0e823327u));
    // Apply70AD40 -> Set911CallTime408FC0, then LockoutCops411410(false).
    if(seconds>s.call911Time)s.call911Time=seconds;
    s.refreshCountdown=0;
    LogInfo("Native police911: id=%x duration=%.9g timer=%.9g countdown=%.9g",id,seconds,s.call911Time,s.refreshCountdown);
    return true;
}
void NativePolicePopulation::AdvancePerpSpeechClock(float scaledStep, float unscaledStep) {
    if(!impl_)return;
    const float seconds = impl_->perpTaskClock.Advance(scaledStep, unscaledStep);
    if (!(seconds > 0)) return;
    // UpdateArgument's FSUB32/FSTP32 has no lower clamp. Negative ages survive.
    impl_->call911Time=math::WithPrecision([&]<class Real>() {
        return math::StoreCalculation32(math::RoundCalculation<Real>(
            math::Calculation(impl_->call911Time)-seconds));
    });
}
float NativePolicePopulation::Perp911CallTime() const{return impl_?impl_->call911Time:0;}
const attrib::NativeAttributeAccess& NativePolicePopulation::DispatchSpeechAttributes() const {return impl_->attributes;}
float NativePolicePopulation::Heat()const{return impl_->policy.Heat();}
bool NativePolicePopulation::PursuitActive()const{return impl_->pursuit;}
void NativePolicePopulation::SetPursuitCameraRequest(void* context,void(*request)(void*)) {
    pursuitCameraContext_=context;pursuitCameraRequest_=request;
}
const car::NativeDrivingVehicle* NativePolicePopulation::PursuitTarget(unsigned index)const {
    const auto& entry=*impl_->entries.at(index);
    return entry.pursuing?entry.pursuitTarget:nullptr;
}
int NativePolicePopulation::PursuitSoundPhase()const {
    return impl_->pursuitSound?impl_->pursuitSound->Phase():2;
}
const NativePursuitSnapshot&NativePolicePopulation::Pursuit()const{return impl_->pursuitState.Snapshot();}
bool NativePolicePopulation::TakeOutcome(NativePursuitSnapshot&out){return impl_->pursuitState.TakeOutcome(out);}
void NativePolicePopulation::EnterSafehouse(){
    auto& s=*impl_;
    if(!s.pursuitState.EnterSafehouse())return;
    s.pursuit=false;s.helicopter.RequestExit();
    for(auto& owned:s.entries){
        auto& e=*owned;e.pursuing=false;e.visibilityClock=.25f;e.lastSightingAge=.25f;
        s.Navigator(e.navigation);e.navigation.field_54=0;e.navigation.laneType=1;
        e.navigation.cookieTrail=&e.trail.ring;e.navigation.trailEnabled=1;
        world::WRoadNav::InitializeAtPoint(&e.navigation,e.vehicle.State().body.data()+12,e.vehicle.State().body.data()+8,0,1);
        e.pathRequested=false;
    }
}
void NativePolicePopulation::SetInfractionReporting(bool allowed){
    impl_->pursuitState.SetInfractionReporting(allowed);
    if(!allowed)impl_->pendingInfractions=0;
}
void NativePolicePopulation::ReportInfraction(unsigned kind){
    auto&s=*impl_;if(!kind)return;
    s.lastOffenceAge=0;
    if(s.pursuit)s.pursuitState.ReportInfraction(kind);
    else if(s.pursuitState.InfractionReporting())s.pendingInfractions|=kind;
}
void NativePolicePopulation::QueueBreakerZone(const float* centre,float radius,float duration) {
    Impl::BreakerZone zone;
    std::copy_n(centre,3,zone.centre.begin());
    zone.radius=radius;
    zone.deadline=math::WithPrecision([&]<class Real>() {
        return math::StoreCalculation32(math::RoundCalculation<Real>(
            math::Calculation(sim::SimulationClock::ElapsedSeconds())+duration));
    });
    impl_->breakerZones.push_back(zone);
}
void NativePolicePopulation::ReportPropertyDamage(int amount,bool sourceOwnerMissing,bool directPlayerContact) {
    auto& s=*impl_;
    s.lastOffenceAge=0;
    const auto& state=s.pursuitState.Snapshot();
    if(!s.pursuit || (state.phase!=NativePursuitPhase::Pursuit && state.phase!=NativePursuitPhase::Cooldown))return;
    if(amount!=0)s.pursuitState.RecordPropertyDamage(static_cast<unsigned>(amount));
    // 429AF1..429B0C checks source.slot54 and direct player causality.
    // The cause dispatcher also admits recent indirect scenery contacts.
    if(directPlayerContact && sourceOwnerMissing && state.timeSinceSeen<7 && s.nearestPursuitVehicle<25.f)ReportInfraction(0x20);
}
void NativePolicePopulation::ReportPlayerCollisions(const car::NativeDrivingVehicle& player,
        std::span<car::NativeDrivingVehicle* const> traffic) {
    auto& s=*impl_;
    for(const auto& event:player.CollisionEvents()) {
        if((event.flags&7u)!=1u || event.firstIdentity!=player.CollisionIdentity())continue;
        if(!(math::LengthOf_410180(event.normalVelocity.values)>4.0))continue;

        // 429C01: the player is the first owner of this contact packet.
        // Compare both velocities along the same normal before attributing fault.
        const bool atFault=math::WithPrecision([&]<class Real>() {
            const auto dot=[&](const float* v) {
                const auto* n=event.normal.values;
                return Real(n[2])*Real(v[2])+Real(n[1])*Real(v[1])+Real(n[0])*Real(v[0]);
            };
            return dot(event.secondVelocity.values)<-dot(event.firstVelocity.values);
        });
        auto cop=std::find_if(s.entries.begin(),s.entries.end(),[&](const auto& entry) {
            return entry->vehicle.CollisionIdentity()==event.secondIdentity;
        });
        if(cop!=s.entries.end()) {
            auto& damaged=(*cop)->damagedByPerp;
            if(atFault && !s.pursuit)s.lastOffenceAge=0;
            if(!damaged && s.pursuit && atFault)ReportInfraction(8);
            s.pursuitState.ObserveCopCollision(event,damaged);
            continue;
        }
        // 429DE3: an insurance claim is reportable on a player pursuit
        // while in sight (433910) and within 25 of a pursuit unit (433C20).
        const bool civilian=std::any_of(traffic.begin(),traffic.end(),[&](const auto* car) {
            return car->CollisionIdentity()==event.secondIdentity;
        });
        if(atFault && civilian) {
            s.lastOffenceAge=0;
            if(!s.pursuit)continue;
            s.pursuitState.RecordTrafficClaim();
            if(s.pursuitState.Snapshot().timeSinceSeen<7 && s.nearestPursuitVehicle<25.f)ReportInfraction(0x10);
        }
    }
}
world::NativeRoadNetwork& NativePolicePopulation::RoadNetwork(){return impl_->roads;}
const frontend::native::NativePlayerCarRide&NativePolicePopulation::Ride(unsigned i)const{return impl_->entries.at(i)->ride;}
const car::DrivingState&NativePolicePopulation::State(unsigned i)const{return impl_->entries.at(i)->vehicle.State();}
}
