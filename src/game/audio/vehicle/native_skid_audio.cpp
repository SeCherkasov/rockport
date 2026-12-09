#include "game/audio/vehicle/native_skid_audio.h"
#include "game/audio/vehicle/native_skid_graph.h"
#include "game/audio/vehicle/native_aems_player_level.h"
#include "game/audio/vehicle/native_siren_playback.h"
#include "game/audio/vehicle/native_siren_stereo.h"
#include "game/audio/vehicle/skid_sound_computation.h"
#include "game/audio/vehicle/wheel_sound_computation.h"
#include "game/audio/curves/gain_curve_tables.h"
#include "game/car/vehicles/native_driving_vehicle.h"
#include "game/car/vehicles/driving_sound_wheels.h"
#include "game/math/precision_arithmetic.h"
#include "platform/fp_environment.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
namespace nfs::audio {
struct NativeSkidAudio::State final:WheelSoundServices,SkidSoundServices {
    NativeSkidGraph graph;
    NativeSirenPlayback pcm;
    NativeSirenStereo stereo;
    WheelSoundRuntime wheel{};
    WheelSoundTelemetry telemetry{};
    WheelSoundSettings wheelSettings{};
    WheelSoundTrace trace{};
    SkidSoundRuntime skid{};
    SkidSoundTelemetry motion{};
    SkidSoundSettings settings{};
    SkidOutputs outputs{};
    SkidRecord record{};
    std::array<unsigned,16> packed{};
    std::array<int,22> submitted{};
    std::array<unsigned,4> terrainKeys{};
    std::map<unsigned,unsigned> terrainSounds;
    std::array<unsigned,2> selectedSounds{};
    unsigned blocked=0;
    bool enabled=true,paused=false,ready=false;
    State(){
        wheel.telemetry=&telemetry;wheel.settings=&wheelSettings;wheel.trace=&trace;wheel.services=this;
        skid.outputs=&outputs;skid.services=this;
        skid.pitchTables={gainCurveStorage.tables.semitoneRatio,gainCurveStorage.tables.centRatio};
    }
    WheelSoundSurface Terrain(unsigned i) override {
        return {&terrainSounds.at(terrainKeys[i]),terrainKeys[i]};
    }
    WheelSoundSurface BlockedSurface() override {return {&blocked,0x8ee645b3u};}
    void AssignSurface(unsigned i,const WheelSoundSurface& value) override {
        if(i<2)selectedSounds[i]=*static_cast<unsigned*>(value.record);
    }
    const unsigned* Levels() override {return packed.data();}
    bool VolumeGate() override {return enabled;}
    const unsigned* SurfaceAttribute(unsigned i) override {return &selectedSounds[1-i];}
    SkidSoundTelemetry& Telemetry() override {return motion;}
    SkidSoundSettings& Settings() override {return settings;}
    void Publish(SkidRecord& source) override {
        std::copy_n(source.parameters,22,submitted.begin());
    }
};
NativeSkidAudio::NativeSkidAudio():state_(std::make_unique<State>()){}
NativeSkidAudio::~NativeSkidAudio()=default;
bool NativeSkidAudio::Load(const std::filesystem::path& bank,const std::filesystem::path& policy,std::string& error){
    try{
        auto next=std::make_unique<State>();
        if(!next->graph.Load(bank,error)||!next->pcm.LoadSamples(bank,next->graph.Samples(),error))return false;
        std::ifstream in(policy);if(!in)throw std::runtime_error("cannot open wheel sound policy");
        std::string line;unsigned seen=0;
        while(std::getline(in,line)){
            std::istringstream row(line);std::string key;if(!(row>>key)||key.starts_with('#'))continue;
            float value;if(!(row>>value)||!std::isfinite(value))throw std::runtime_error("invalid wheel sound policy");
            unsigned slot=0;float* target=nullptr;
            if(key=="ahead"){slot=0;target=&next->wheelSettings.aheadScale;}
            else if(key=="up"){slot=1;target=&next->wheelSettings.upScale;}
            else if(key=="longitudinal"){slot=2;target=&next->wheelSettings.forceScale[0];}
            else if(key=="lateral"){slot=3;target=&next->wheelSettings.forceScale[1];}
            else if(key=="output-low"){slot=4;target=&next->wheelSettings.outputLow;}
            else if(key=="output-high"){slot=5;target=&next->wheelSettings.outputHigh;}
            else if(key=="input-low"){slot=6;target=&next->wheelSettings.inputLow;}
            else if(key=="input-high"){slot=7;target=&next->wheelSettings.inputHigh;}
            else throw std::runtime_error("unknown wheel sound policy field");
            if(seen&(1u<<slot))throw std::runtime_error("duplicate wheel sound policy field");
            seen|=1u<<slot;*target=value;
        }
        if(seen!=255)throw std::runtime_error("incomplete wheel sound policy");
        if(std::fabs(next->wheelSettings.inputHigh-next->wheelSettings.inputLow)<1.e-6f)
            next->wheelSettings.inputHigh+=1.e-6f;
        next->record.parameters[18]=25000;next->record.parameters[20]=32767;
        // BuildInitial's normal player mode is0. The backend exists before
        // activation: this inner identifies a loaded, executable C++ graph/PCM.
        next->record.inner=&next->graph;next->skid.record=&next->record;next->skid.enabled=1;
        next->ready=true;state_=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
void NativeSkidAudio::UpdateSource(const car::DrivingState& car,const car::DrivingSoundWheels& source){
    auto& s=*state_;if(!s.ready||s.paused)return;
    s.telemetry.carKind=0;
    const auto convert=[](float* to,const float* from){to[0]=from[2];to[1]=-from[0];to[2]=from[1];};
    // Wheel4BB580 reads VehicleSoundState+10 and+20, respectively.
    convert(s.telemetry.up,car.body.data()+8);convert(s.telemetry.ahead,car.body.data());
    convert(s.telemetry.position,car.body.data()+12);convert(s.motion.motion.velocity,car.velocity.data());
    s.motion.wheelFront=source.understeer;s.motion.wheelRear=source.oversteer;
    for(unsigned i=0;i<4;++i){
        const auto& original=source.wheels[i];auto& to=s.telemetry.wheels[i];
        math::WithPrecision([&]<class Real>{
            const auto band=math::RoundCalculation<Real>(math::Calculation(original.toleratedSlip)*.2f);
            math::Calculation force=0;
            if(math::Calculation(original.slip)>band)force=math::RoundCalculation<Real>(math::Calculation(original.slip)-band);
            else if(-band>math::Calculation(original.slip))force=math::RoundCalculation<Real>(band+original.slip);
            to.force[0]=math::StoreCalculation32(force);to.force[1]=-original.skid;
        });
        to.magnitude=original.magnitude;to.grounded=original.grounded;
        to.reading=original.reading;to.surfaceKind=original.tireState;
        s.terrainKeys[i]=original.surfaceKey;s.terrainSounds[original.surfaceKey]=original.surfaceSound;
    }
    s.blocked=source.blockedSurfaceSound;
    s.terrainSounds[source.sharedSurfaceKey]=source.sharedSurfaceSound;
    // InitializeDefaultSurface/SimSurface_InitSystem, independent of wheel0.
    for(auto& surface:s.wheel.surfaces)if(!surface.record)
        surface={&s.terrainSounds.at(source.sharedSurfaceKey),source.sharedSurfaceKey};
    UpdateWheelSoundParameters(s.wheel);
    s.settings.firstEnabled=s.wheel.endPairActive;s.settings.secondEnabled=s.wheel.middlePairActive;
    for(unsigned axle=0;axle<2;++axle){
        const unsigned a=axle*2,b=a+1,first=axle*3;
        s.settings.pairs[first][0]=s.wheel.forces[b].longitudinal;s.settings.pairs[first][1]=s.wheel.forces[a].longitudinal;
        s.settings.pairs[first+1][0]=s.wheel.forces[b].lateral;s.settings.pairs[first+1][1]=s.wheel.forces[a].lateral;
        s.settings.pairs[first+2][0]=s.wheel.levels[b];s.settings.pairs[first+2][1]=s.wheel.levels[a];
    }
    UpdateSkidSound(s.skid);PublishSkidSound(s.skid);
}
void NativeSkidAudio::SetPacked(std::span<const unsigned,16> packed){std::copy(packed.begin(),packed.end(),state_->packed.begin());}
void NativeSkidAudio::SetSpatialEnabled(bool enabled){state_->enabled=enabled;}
std::array<int,4> NativeSkidAudio::Outputs()const{const auto& o=state_->outputs;return {o.front,o.rear,o.frontCopy,o.combined};}
void NativeSkidAudio::Advance(const NativeSirenGraph::Random& random){
    auto& s=*state_;if(!s.ready||s.paused)return;
    struct Restore {platform::NativeFpMode previous=platform::NativeFpMode::Capture();~Restore(){previous.Apply();}} restore;
    platform::NativeFpMode::ApplyDeviceMode();
    for(unsigned i=0;i<7;++i)if(s.pcm.PlayerFinished(i))s.graph.PlayerFinished(i);
    const auto players=s.graph.Update(std::span<const int,22>(s.submitted),20,random);
    for(unsigned i=0;i<players.size();++i){
        const auto& p=players[i];if(!p.active){s.pcm.StopPlayer(i);continue;}
        const float rate=std::clamp(p.parameters[0],0,65535)/4096.f;
        if(rate==0){s.pcm.StopPlayer(i);continue;}
        const auto pan=s.stereo.Levels(unsigned(p.parameters[3])&65535u);
        const float level=NativeAemsPlayerLevel(p.parameters[2],p.parameters[8]);
        std::string error;if(!s.pcm.SetPlayer(i,p.selector,rate,pan[0]*level,pan[1]*level,s.pcm.SampleLoops(p.selector),p.restart,error))throw std::runtime_error(error);
    }
}
void NativeSkidAudio::Render(std::span<short> out,unsigned rate){
    auto& s=*state_;if(!s.ready||s.paused)return;
    struct Restore {platform::NativeFpMode previous=platform::NativeFpMode::Capture();~Restore(){previous.Apply();}} restore;
    platform::NativeFpMode::ApplyDeviceMode();s.pcm.Render(out,rate);
}
void NativeSkidAudio::Pause(bool paused){state_->paused=paused;}
}
