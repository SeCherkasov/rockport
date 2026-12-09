#include "native_race_sirens.h"
#include "native_siren_mix.h"
#include "native_siren_playback_adapter.h"
#include "game/ai/pursuit/native_police_population.h"
#include "game/car/vehicles/native_driving_vehicle.h"
#include "game/camera/controllers/native_driving_camera.h"
#include "game/camera/views/camera_frame.h"
#include "game/audio/controllers/position_sound_native.h"
#include "game/audio/controllers/engine_sound_computation.h"
#include "game/audio/curves/gain_curve_tables.h"
#include "game/audio/vehicle/vehicle_signal_native.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/scalar/random.h"
#include <algorithm>
#include <bit>
#include <cstring>
#include <vector>
#include <chrono>
namespace nfs::math {unsigned RandomBelow_45d9a0(unsigned,unsigned*);}
namespace nfs::audio {
namespace {
std::array<float,3> Audio(const float*p){return {p[2],-p[0],p[1]};}
struct PositionServices final:PositionSoundServices{bool HasLiveEntry(unsigned)override{return true;}};
}
struct NativeRaceSirens::State {
    std::shared_ptr<NativeSirenPlaybackAdapter> playback;
    NativeSirenMix mix;
    NativeSirenMix::Shared shared;
    unsigned randomState=0,ticks=0,masterMask=1,alternateMode=0;
    struct Counter {
    unsigned counter[6]{0xf22d0e56u,0x883126e9u,0xc624dd2fu,0x0702c49cu,0x9e353f7du,0x6fdf3b64u};
    unsigned Next();
    };
    std::shared_ptr<Counter> random=std::make_shared<Counter>();
    float clock=0,tickScale=.001f,distanceScale=.0125f,lastHorn=0,notice=0,probability=0,restBias=0,durationBias=0;
    unsigned char raceMode=0;
    const float* volatile leading=nullptr;const float* volatile second=nullptr;
    int listenerCount=0;PitchCurveTables pitch{gainCurveStorage.tables.semitoneRatio,gainCurveStorage.tables.centRatio};
    std::unique_ptr<VehicleSignalEnvironment> signal;
    std::array<float,3> cameraPosition{},previousCamera{},cameraVelocity{},playerPosition{},playerVelocity{};
    PositionServices positionServices;unsigned requested=0,mode=0;int secondary=0;
    ListenerVectorStorage vectors{};ListenerProjectionStorage projections{};ListenerReferenceStorage references{};ListenerPlanarPositions carPositions{};
    float firstAux[2][4]{},secondAux[2][4]{},markers[2][4]{};PositionSoundScratch scratch{};
    PositionSoundEnvironment position{positionServices,requested,mode,secondary,vectors,projections,references,carPositions,firstAux,secondAux,markers,scratch};
    bool haveCamera=false;
    ObjectPositionSoundController momentGeometry{},helicopterGeometry{};
    std::array<unsigned,16> helicopterPosition{};
    std::array<unsigned,16> momentPosition{};
    struct Car {
        const car::DrivingState* identity=nullptr;
        NativeSirenMix::Voice mix;
        std::array<float,3> position{},heading{},velocity{};
        float extent=1,age=0,clock=0;int marker=-1,mode=0;unsigned key=0,step=0;unsigned char active=1,horn=0,hornType=0;
        VehicleSignalBody body{heading.data(),position.data(),velocity.data(),extent,age,mode,marker,horn,hornType};
        VehicleSignalSource source{&body,key,active,clock,step};
        int levels[16]{};
        NativeSirenSound sound;
        ObjectPositionSoundController geometry{};
        explicit Car(VehicleSignalEnvironment&e):sound{.car=&source,.environment=e}{
            sound.levels=levels;sound.packedParameters=mix.packed.data();geometry.output=mix.position.data();geometry.position=position.data();geometry.referencePosition=velocity.data();sound.InitializeSfx();
        }
        ~Car(){sound.ReleaseVoice();}
    };
    std::vector<std::unique_ptr<Car>> cars;
    int pointOfView=7;
    RearPositionSourceState rearSource{};
    // CreateState4E5970 copies the player manager's stateCount, initially0.
    RearPositionSourceOwner rearOwner{0,&rearSource};
    RearPositionSoundController rearGeometry{};
    std::array<unsigned,16> rearPosition{};
    ~State(){if(playback){
        playback->SetCarPositionQuery({});playback->SetRearPositionQuery({});
        playback->SetGameRandomStateQuery({});playback->SetGameRandomQuery({});
    }}
    std::array<unsigned,16> PositionAudio(const float source[3]) {
        momentGeometry.output=momentPosition.data();
        momentGeometry.position=source;
        // Angles share ObjectPosition's native path; this query has no
        // vehicle-velocity input and does not manufacture doppler values.
        const unsigned elapsed=0;
        momentGeometry.Update(position,elapsed);
        momentGeometry.position=nullptr;
        return momentPosition;
    }
    std::optional<std::array<unsigned,16>> RearPosition(const car::DrivingState& car) {
        if(!haveCamera)return {};
        const auto origin=Audio(car.body.data()+12),direction=Audio(car.body.data()+8);
        std::copy(origin.begin(),origin.end(),rearSource.origin);
        std::copy(direction.begin(),direction.end(),rearSource.direction);
        rearGeometry.owner=&rearOwner;rearGeometry.shape=&pointOfView;
        rearGeometry.base.output=rearPosition.data();
        rearGeometry.base.position=rearGeometry.rearPoint;
        rearGeometry.base.controlSource=rearSource.direction;
        const unsigned elapsed=0;rearGeometry.Update(position,elapsed);
        return rearPosition;
    }
    std::optional<std::array<unsigned,16>> CarPosition(const car::DrivingState& car) {
        if(!haveCamera)return std::nullopt;
        const auto origin=Audio(car.body.data()+12),direction=Audio(car.body.data()+8);
        float point[3];
        PublishEngineSoundPoint(point,origin.data(),direction.data(),int(pointOfView));
        return PositionAudio(point);
    }
};
unsigned NativeRaceSirens::State::Counter::Next(){
        const unsigned low=counter[4],step=counter[5],first=low+step;const unsigned carry=first<step||first<low;
        const unsigned running=first+counter[3]+carry,c2=running<counter[3];counter[4]=first;counter[3]=running;
        const unsigned next=running+counter[2]+c2,c3=next<counter[2];counter[2]=next;
        const unsigned last=next+counter[1]+c3,c4=last<counter[1];counter[1]=last;counter[0]+=last+c4;
        if(++counter[5]==0&&++counter[4]==0&&++counter[3]==0&&++counter[2]==0&&++counter[1]==0)++counter[0];return counter[0];
    }
NativeRaceSirens::NativeRaceSirens():state_(std::make_unique<State>()){}
NativeRaceSirens::~NativeRaceSirens()=default;
bool NativeRaceSirens::Load(const std::filesystem::path&root,std::string&error){
    auto next=std::make_unique<State>();if(!next->mix.Load(root/"SOUND/MIXMAPS/MAPOUTPUT.mxb",error))return false;
    next->randomState=math::RandomBelow(0xffffffffu); // EAXSound initialization seeds its independent audio LCG through 45DA30.
    const auto ticks=unsigned(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
    for(auto&word:next->random->counter)word+=ticks;
    next->playback=std::make_shared<NativeSirenPlaybackAdapter>(root/"SOUND/IG_GLOBAL/SIREN_MB.abk",[counter=next->random]{return counter->Next();},20);
    next->playback->SetCarPositionQuery([owner=next.get()](const car::DrivingState& car){
        return owner->CarPosition(car);
    });
    next->playback->SetRearPositionQuery([owner=next.get()](const car::DrivingState& car){
        return owner->RearPosition(car);
    });
    next->playback->SetGameRandomStateQuery([owner=next.get()](const std::function<void(unsigned*,float)>& action){
        action(&owner->randomState,owner->clock);
    });
    next->playback->SetGameRandomQuery([owner=next.get()](unsigned range){
        return math::RandomBelow_45d9a0(range,&owner->randomState);
    });
    auto* probe=next->playback->Allocate(SignalVoiceKind::Siren);
    const int ready=next->playback->Build(SignalVoiceKind::Siren,*probe);
    next->playback->Release(SignalVoiceKind::Siren,probe);
    if(ready<0){error=next->playback->Failure();return false;}
    next->signal=std::make_unique<VehicleSignalEnvironment>(VehicleSignalEnvironment{*next->playback,next->pitch,next->randomState,next->ticks,next->masterMask,next->tickScale,next->distanceScale,next->leading,next->second,nullptr,next->listenerCount,next->lastHorn,next->notice,next->probability,next->restBias,next->durationBias,next->raceMode,next->alternateMode});
    state_=std::move(next);return true;
}
std::array<unsigned,16> NativeRaceSirens::MomentPosition(const float source[3]) {
    auto point=Audio(source);
    return state_->PositionAudio(point.data());
}
std::array<unsigned,16> NativeRaceSirens::HelicopterPosition(const float source[3],const float velocity[3],float seconds) {
    auto&s=*state_;const auto point=Audio(source),speed=Audio(velocity);
    s.helicopterGeometry.output=s.helicopterPosition.data();
    s.helicopterGeometry.position=point.data();s.helicopterGeometry.referencePosition=speed.data();
    const unsigned elapsed=std::bit_cast<unsigned>(seconds);s.helicopterGeometry.Update(s.position,elapsed);
    s.helicopterGeometry.position=nullptr;s.helicopterGeometry.referencePosition=nullptr;
    return s.helicopterPosition;
}
void NativeRaceSirens::SetVolumes(std::span<const float,7>v){state_->shared.master=v[0];state_->shared.sfx=v[4];}
std::shared_ptr<NativeSirenPlaybackAdapter> NativeRaceSirens::Playback()const{return state_->playback;}
void NativeRaceSirens::Update(float seconds,const ai::NativePolicePopulation&police,const car::DrivingState&player,const camera::NativeDrivingCamera&camera){
    auto&s=*state_;if(!s.signal)return;
    s.pointOfView=camera.AudioTargetPointOfView();
    float eye[3],forward[3];std::memcpy(eye,reinterpret_cast<const unsigned char*>(&camera.Frame())+0x40,12);std::memcpy(forward,reinterpret_cast<const unsigned char*>(&camera.Frame())+0x50,12);
    s.cameraPosition=Audio(eye);s.playerPosition=Audio(player.body.data()+12);s.playerVelocity=Audio(player.velocity.data());
    // A presented view is valid even when the frontend's integer-ms slice is
    // zero. Publish it before the time gate; no sound clock or voice advances.
    for(unsigned i=0;i<3;++i) {
        if(!s.haveCamera)s.cameraVelocity[i]=0;
        else if(seconds>0)s.cameraVelocity[i]=(s.cameraPosition[i]-s.previousCamera[i])/seconds;
        if(!s.haveCamera||seconds>0)s.previousCamera[i]=s.cameraPosition[i];
        s.firstAux[0][i]=s.playerVelocity[i];
        s.secondAux[0][i]=s.cameraVelocity[i];
        s.markers[0][i]=s.playerPosition[i];
    }
    s.haveCamera=true;s.leading=s.cameraPosition.data();s.second=s.playerPosition.data();
    s.vectors.points[0]={std::bit_cast<unsigned>(s.cameraPosition[0]),s.cameraPosition[1],s.cameraPosition[2],0};
    s.projections.points[0]={s.cameraPosition[0],s.cameraPosition[1]};s.carPositions[0]={s.playerPosition[0],s.playerPosition[1]};
    const auto direction=Audio(forward),carDirection=Audio(player.body.data()+8);float flat[2]{};
    math::NormalisePlanar(flat,direction.data());s.references.directionCopies[0]={flat[0],flat[1]};math::NormalisePlanar(flat,carDirection.data());s.references.flatCarPlaces[0]={flat[0],flat[1]};
    if(seconds<=0)return;
    s.clock+=seconds;s.ticks=unsigned(s.clock*1000);
    // Population retires unique Entry objects; vector indices can change
    // while the remaining vehicle/state addresses and sound voices stay live.
    std::vector<std::unique_ptr<State::Car>> current;
    current.reserve(police.Count());
    for(unsigned i=0;i<police.Count();++i){
        const auto* identity=&police.State(i);
        auto found=std::find_if(s.cars.begin(),s.cars.end(),[&](const auto&car){return car&&car->identity==identity;});
        if(found!=s.cars.end())current.push_back(std::move(*found));
        else{
            auto car=std::make_unique<State::Car>(*s.signal);
            car->identity=identity;current.push_back(std::move(car));
        }
    }
    // Destroy only retired owners; survivors keep AEMS, timers and PCM cursors.
    s.cars=std::move(current);
    std::vector<NativeSirenMix::Voice*> voices;
    for(unsigned i=0;i<s.cars.size();++i){auto&c=*s.cars[i];const auto&vehicle=police.State(i);c.position=Audio(vehicle.body.data()+12);c.heading=Audio(vehicle.body.data()+8);c.velocity=Audio(vehicle.velocity.data());c.marker=police.SirenMarker(i);c.age=police.SirenLevel(i);c.clock=s.clock;c.step=std::bit_cast<unsigned>(seconds);c.key=i;
        c.geometry.Update(s.position,c.step);voices.push_back(&c.mix);
    }
    // Drive camera mode 0 selects the authored default spatial entry. The
    // isolated native runtime has no UVES, speech or compression events yet;
    // their untriggered envelope contributions retain 4F17F0's zero level.
    s.mix.Update(voices,0,s.shared);
    for(auto&c:s.cars){c->sound.UpdateActivation();c->sound.Process();}
}
}
