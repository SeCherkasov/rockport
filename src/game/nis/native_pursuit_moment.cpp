#include "game/nis/native_pursuit_moment.h"
#include "game/time/native_real_time.h"
#include "game/nis/native_activity_resources.h"
#include "game/render/resources/native_track_archive.h"
#include "game/world/collision/native_scenery_physics.h"
#include "game/anim/world_scene/world_configuration.h"
#include "game/anim/controllers/camera_moment_records.h"
#include "game/world/roads/native_road_network.h"
#include "game/ai/pursuit/native_police_population.h"
#include "game/ai/racing/native_race_driver.h"
#include "game/ai/racing/native_race_navigation.h"
#include "game/ai/racing/native_race_performance.h"
#include "game/attrib/images/native_driving_attributes.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/geometry/geometry_kernels.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/vectors/vector_products.h"
#include "game/math/legacy/best_aligned_link.h"
#include "game/math/scalar/tableangle.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/matrices/matrix.h"
#include "game/math/transforms/transform.h"
#include "game/sim/clock.h"
#include "game/string/string.h"
#include "platform/game_directory.h"
#include "core/hash.h"
#include "core/log.h"
#include <algorithm>
#include <bit>
#include <cstring>
#include <cmath>
#include <fstream>
#include <sstream>

namespace nfs::nis {
namespace {
using Bytes=std::span<const unsigned char>;
ai::NativeRaceDriverBody ObserveDriverBody(const car::NativeDrivingVehicle& vehicle) {
    const auto& physical=vehicle.State();
    float forwardVelocity=0;
    for(unsigned i=0;i<3;++i)forwardVelocity+=physical.velocity[i]*physical.body[8+i];
    return {physical.body,physical.speed,physical.airborne,
            forwardVelocity<0?-physical.speed:physical.speed};
}
unsigned Word(Bytes bytes,std::size_t at) {
    unsigned result=0;
    if(at<=bytes.size()&&bytes.size()-at>=4)std::memcpy(&result,bytes.data()+at,4);
    return result;
}
template<class Visitor>bool Chunks(Bytes bytes,Visitor&& visit,std::string& error) {
    for(std::size_t p=0;p<bytes.size();) {
        if(bytes.size()-p<8 || Word(bytes,p+4)>bytes.size()-p-8) {
            error="invalid Moment resource chunk";
            return false;
        }
        const auto size=Word(bytes,p+4);
        if(!visit(Word(bytes,p),bytes.subspan(p+8,size)))return false;
        p+=8+size;
    }
    return true;
}
bool HasNearbyPursuer(const car::DrivingState& player,const ai::NativePolicePopulation& cops) {
    // NearbyMoment641520: only real enabled cops attached to this player.
    for(unsigned i=0;i<cops.Count();++i) {
        if(!cops.IsPursuing(i))continue;
        const auto& cop=cops.State(i);
        const bool nearby=math::WithPrecision([&]<class Real>() {
            const auto round=[](math::Calculation value){return math::RoundCalculation<Real>(value);};
            const float distance=math::StoreCalculation32(math::geometry::Distance2D(
                player.body.data()+12,cop.body.data()+12));
            float direction[3];
            math::NormalisedDifference_410070(cop.body.data()+12,player.body.data()+12,direction);
            const auto dot=round(round(round(math::Calculation(direction[2])*player.body[10])+
                round(math::Calculation(direction[1])*player.body[9]))+
                round(math::Calculation(direction[0])*player.body[8]));
            const auto limit=round(round(round(dot+1)*30)+20);
            return distance<limit;
        });
        if(nearby)return true;
    }
    return false;
}
}
struct NativePursuitMoment::State {
    NativeActivityScene scene;
    time::NativeNisFrameTimeLimit frameTimeLimit;
    car::NativeDrivingVehicle* player=nullptr;
    world::NativeRoadNetwork roads;
    world::RoadNavigationBindings movement{};
    world::RoadSearchBindings search{};
    world::WRoadNav navigation{};
    world::InlineCookieTrail trail{};
    ai::NativeRaceDriver driver;
    ai::NativeRacePerformance performance;
    ai::NativeAiActionClock actionClock;
    ai::NativeRaceDriverTuning tuning{};
    float accelerationStrength=0;
    unsigned marker=0;
    bool firstFrame=true,pendingPresentation=false;
};
NativePursuitMoment::NativePursuitMoment()=default;
NativePursuitMoment::~NativePursuitMoment() {
    if(state_ && state_->player)state_->player->SetPlayerAIControl(false);
}
bool NativePursuitMoment::Active() const {return bool(state_);}
bool NativePursuitMoment::Offer(const std::filesystem::path& root,
    const world::NativeSceneryRaceNis& request,const render::NativeTrackArchive& archive,
    const world::WorldQueryScene& collision,car::NativeDrivingVehicle& player,
    const ai::NativePolicePopulation& cops,float lastMoment,bool enabled,std::string& error) {
    error.clear();
    if(state_ || !enabled || request.scene.empty() || request.marker!=0 ||
       str::CompareNoCase(request.type.c_str(),"Moment")!=0)return true;
    const bool stale=math::WithPrecision([&]<class Real>() {
        return math::RoundCalculation<Real>(math::Calculation(sim::SimulationClock::ElapsedSeconds())-lastMoment)>2;
    });
    if(stale || !HasNearbyPursuer(player.State(),cops))return true;
    // This owner is offered only from live free roam, outside the frontend,
    // startup/arrest director and secondary camera blend owners.
    std::ifstream manifest(platform::BundledAssetPath("manifests/activity-resources.txt"));
    std::string line,path;
    while(std::getline(manifest,line)) {
        if(line.empty()||line[0]=='#')continue;
        std::istringstream row(line);
        std::string kind;
        if(!(row>>kind>>path)||kind!="directory") {error="invalid Moment activity manifest";return false;}
    }
    file::ResourceBundle directory;
    if(path.empty()||!directory.Read(root/path,error))return false;
    Bytes candidates;
    if(!Chunks(directory.Bytes(),[&](unsigned kind,Bytes payload) {
        if(kind!=0x80037050u)return true;
        return Chunks(payload,[&](unsigned child,Bytes data) {
            if(child==0x37070u)candidates=data;
            return true;
        },error);
    },error))return false;
    const auto sceneKey=str::Hash(request.scene.c_str());
    if(candidates.size()<0xc9c)return true;
    const auto count=Word(candidates,0x14);
    if(count>(candidates.size()-0xc9c)/8) {error="truncated Moment candidate keys";return false;}
    int nameIndex=-1;
    for(unsigned i=0;i<count;++i)if(Word(candidates,0xc9c+i*8)==sceneKey) {
        nameIndex=std::bit_cast<int>(Word(candidates,0xca0+i*8));
        break;
    }
    if(!anim::FindCameraMomentRecord(nameIndex))return true;
    struct Markers {
        const render::NativeTrackArchive& archive;
        anim::PlaybackMarker head{};
        std::vector<anim::PlaybackMarker> rows;
        void Rebuild(unsigned hash) {
            rows.clear();
            for(const auto& marker:archive.MomentMarkers())if(marker.hash==hash) {
                anim::PlaybackMarker row{};
                row.hash=hash;
                std::copy(marker.position.begin(),marker.position.end(),row.position);
                row.heading=marker.heading;
                rows.push_back(row);
            }
            head.next=rows.empty()?&head:rows.data();
            for(unsigned i=0;i<rows.size();++i)rows[i].next=i+1<rows.size()?&rows[i+1]:&head;
        }
    } markers{archive};
    const volatile int keyCount=1;
    const anim::PlaybackCandidateKey key{sceneKey,nameIndex};
    const volatile float headingPenalty=25.f; // 8EC210.
    anim::PlaybackCandidates source{keyCount,&key,markers.head,&markers,
        [](void*,int index)->const char* {const auto* record=anim::FindCameraMomentRecord(index);return record?record->name:nullptr;},
        str::Hash,[](void* p,unsigned hash){static_cast<Markers*>(p)->Rebuild(hash);},headingPenalty};
    const auto& body=player.State().body;
    float origin[]{body[14],-body[12],body[13]};
    const float turns=math::WithPrecision([&]<class Real>() {
        return math::StoreCalculation32(math::RoundCalculation<Real>(
            math::Calculation(1)-math::TableAngleScrubbed(body[0],body[2])));
    });
    const int heading=math::WithPrecision([&]<class Real>() {
        return math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(
            math::Calculation(turns)*65536.f));
    });
    int matched=-1;
    float score=75.f;
    auto* selected=anim::ClosestPlaybackMarker(source,sceneKey,origin,&matched,&score,heading);
    if(!selected || !(score<75.f))return true;
    NativeActivityScenePlacement placement;
    placement.collision=&collision;
    math::PermuteMatrixAxes(placement.followedCar.data(),body.data());
    placement.followedCar[12]=body[14];
    placement.followedCar[13]=-body[12];
    placement.followedCar[14]=body[13];
    volatile unsigned position[3];
    for(unsigned i=0;i<3;++i)position[i]=std::bit_cast<unsigned>(selected->position[i]);
    volatile unsigned short angle=selected->heading;
    anim::PlaybackOrigin playbackOrigin{position,angle};
    float spin[16],shift[16];
    const unsigned active=1;
    anim::BuildPlaybackOriginMatrices(playbackOrigin,collision,spin,shift,active);
    math::MultiplyMatricesBuffered(spin,shift,placement.origin.data());
    auto next=std::make_unique<State>();
    if(!next->scene.Load(root,directory.Bytes(),request.scene,error,&placement) ||
       !next->roads.LoadFromRoot(root,error) || !next->performance.Initialize(player.Attributes(),error))return false;
    next->movement=next->roads.Navigation();
    next->movement.updateTrail=ai::UpdateNativeRaceTrail;
    next->search={next->roads.Search(),[](const world::WRoadNav& nav,int segment) {
        return ai::NativeRaceTrailContains(const_cast<world::WRoadNav&>(nav),unsigned(segment),true);
    },nullptr};
    auto& nav=next->navigation;
    nav.movementBindings=&next->movement;
    nav.searchBindings=&next->search;
    nav.navigationMode=2;
    nav.field_7c=1;
    nav.field_54=1;
    nav.field_2da=0xffff;
    nav.field_88=player.HalfExtents()[0];
    nav.cookieTrail=&next->trail.ring;
    nav.trailEnabled=1;
    next->trail.ring.capacity=32;
    next->trail.ring.lastIndex=-1;
    world::WRoadNav::SetPathPolicy(&nav,1);
    if(!world::WRoadNav::InitializeAtPoint(&nav,body.data()+12,body.data()+8,1,1))return true;
    const auto& attrs=player.Attributes();
    const auto reference=attrs.Value(HashString("pvehicle"),attrs.Record(attrib::ReferenceKey::Vehicle).key,0x22515733u);
    const auto driverClass=Word(reference,0),driverKey=Word(reference,4);
    const auto strength=attrs.Value(driverClass,driverKey,0xec57e16bu);
    const auto acceleration=attrs.Value(driverClass,driverKey,0xcc320329u);
    next->tuning.strength=std::bit_cast<float>(Word(strength,0));
    next->accelerationStrength=std::bit_cast<float>(Word(acceleration,0));
    if(!(next->tuning.strength>0) || !std::isfinite(next->tuning.strength) ||
       !(next->accelerationStrength>0) || !std::isfinite(next->accelerationStrength)) {
        error="Moment player has no authored racer driver tuning";
        return false;
    }
    next->tuning.skill=1.f; // AIPerp constructor409060, retained by Human4291C0.
    next->driver.BeginRoadAction(ObserveDriverBody(player));
    next->player=&player;
    player.SetPlayerAIControl(true);
    state_=std::move(next);
    state_->frameTimeLimit.Begin();
    LogInfo("Native Moment started: source=%u scene=%s markerType=%d matched=%d score=%.6f",
        request.sceneryRecord,request.scene.c_str(),nameIndex,matched,score);
    return true;
}
bool NativePursuitMoment::Drive(float dt,car::NativeDrivingVehicle& player,
    car::DrivingControls& controls,std::string& error) {
    if(!state_)return true;
    auto& s=*state_;
    const auto body=ObserveDriverBody(player);
    const auto& parameters=player.Parameters();
    s.tuning.maximumSpeed=parameters.maxSpeed;
    s.tuning.minimumGrip=parameters.minGrip;
    s.tuning.maximumGrip=parameters.maxGrip;
    s.tuning.steeringPeriod=parameters.steeringPeriod;
    s.tuning.potentialAcceleration=math::WithPrecision([&]<class Real>() {
        return math::StoreCalculation32(math::RoundCalculation<Real>(
            math::Calculation(s.performance.Acceleration(std::max(body.speed,s.driver.SpeedLimit())))*s.accelerationStrength));
    });
    ai::RecoverNativeRaceRoadPath(s.navigation,body.matrix.data()+12,body.matrix.data()+8,s.driver.LookAhead(body.speed));
    ai::NativeRaceDriverTarget target;
    if(!s.driver.Navigate(s.navigation,body,target,error)) {
        std::copy_n(body.matrix.data()+12,3,target.position.begin());
        target.stopped=true;
        error.clear();
    }
    const auto input=s.driver.Update(dt,body,target,s.tuning,player,s.actionClock.Advance(dt));
    s.driver.ResetRecoveredNavigation(s.navigation);
    controls={input.throttle,input.brake,input.steer,input.handbrake,false,0};
    return true;
}
bool NativePursuitMoment::Advance(float seconds,const car::NativeDrivingVehicle& player,std::string& error) {
    if(!state_)return true;
    const auto& body=player.State().body;
    float followed[16];
    math::PermuteMatrixAxes(followed,body.data());
    followed[12]=body[14];followed[13]=-body[12];followed[14]=body[13];
    const float elapsed=state_->firstFrame?0.f:seconds;
    state_->firstFrame=false;
    if(!state_->scene.RefreshFollowedCar(followed,error)||!state_->scene.Advance(elapsed,error))return false;
    state_->pendingPresentation=true;
    return true;
}
const NativeActivitySceneFrame* NativePursuitMoment::Frame() const {return state_?state_->scene.Frame():nullptr;}
bool NativePursuitMoment::MotionBlurAllowed()const{return state_&&state_->scene.MotionBlurAllowed();}
bool NativePursuitMoment::Presented(car::NativeDrivingVehicle& player,std::string& error) {
    if(!state_||!state_->pendingPresentation||!state_->scene.Frame())return true;
    if(!state_->scene.Presented(state_->scene.Frame()->serial,error))return false;
    state_->pendingPresentation=false;
    if(state_->scene.Finished())Cancel(player);
    return true;
}
void NativePursuitMoment::Cancel(car::NativeDrivingVehicle& player) {
    if(!state_)return;
    player.SetPlayerAIControl(false);
    state_.reset();
    LogInfo("Native Moment finished: live player input restored");
}
}
