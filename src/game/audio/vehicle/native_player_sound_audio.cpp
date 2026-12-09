#include "game/audio/vehicle/native_player_sound_audio.h"
#include "game/audio/vehicle/native_bottomout_audio.h"
#include "game/audio/vehicle/native_skid_audio.h"
#include "game/audio/controllers/physics_sound_gear_level.h"
#include "game/audio/vehicle/native_siren_playback_adapter.h"
#include "game/audio/mixer/native_player_mix_inputs.h"
#include "game/audio/controllers/master_volume_native.h"
#include "game/audio/controllers/master_volume_levels.h"
#include "game/audio/controllers/physics_sound_computation.h"
#include "game/audio/controllers/physics_sound_velocity_levels.h"
#include "game/audio/streams/native_moment_mix.h"
#include "game/car/vehicles/native_driving_vehicle.h"
#include "platform/game_directory.h"
#include "platform/fp_environment.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
namespace nfs::audio {
struct NativePlayerSoundAudio::State {
    std::shared_ptr<NativeSirenPlaybackAdapter> spatial;
    NativeBottomOutAudio bottom;
    NativeSkidAudio skid;
    std::filesystem::path skidBank;
    NativePlayerMixOutput output,nitrousPitch,skidOutput,commonOutput;
    NativePlayerMixInputs inputs;
    std::array<unsigned,18> routing{};
    unsigned requested=0,collected=0,previousMode=0;
    std::array<int,15> master{},speech{};
    std::array<int,4> physics{};
    int physicsGear=0;
    // SetOutCallback clears all15 words. Configure4C? publishes slot11 only
    // when the player's real pvehicle attribute0xEACB7696 is enabled.
    int physicalFlag=0,cellCallLevel=0;
    MasterVolumeSettings settings{};
    std::filesystem::path package,bank;
    bool loaded=false,paused=false,spatialEnabled=true;
    double untilUpdate=0;
    unsigned char bottomRequest=0;
    unsigned bottomStrength=0;
    State(){for(auto& gain:settings.levels)gain=1;}
    std::optional<int> Raw(unsigned key,const NativePlayerSoundFrame& frame) const {
        const unsigned identity=key&0xe0fffff0u,slot=key&15u;
        if(identity==0x60000000u&&(slot<6||slot==8))return master[slot];
        if(identity==0x60000010u&&slot<14)return (collected&(1u<<slot))?32767:0;
        if(identity==0x40000010u&&(slot==0||slot==3||slot==4))return speech[slot];
        if(identity==0x40000040u) {
            int value;if(frame.common&&frame.common->Read(key,value))return value;
            return {};
        }
        if(identity==0x60020000u) {
            if(slot<physics.size())return physics[slot];
            if(slot==6)return physicsGear;
            if(slot==11)return physicalFlag;
        }
        if(identity==0x60020050u&&slot==1)return frame.engineCompression;
        if(identity==0x40020070u&&slot<4)return skid.Outputs()[slot];
        if(identity==0x40020030u&&slot==7)return frame.shiftLimit;
        if(identity==0x400200d0u&&slot<bottom.Levels().size())return std::bit_cast<int>(bottom.Levels()[slot]);
        return {};
    }
};
NativePlayerSoundAudio::NativePlayerSoundAudio():state_(std::make_unique<State>()){}
NativePlayerSoundAudio::~NativePlayerSoundAudio()=default;
bool NativePlayerSoundAudio::Load(const std::filesystem::path& root,const std::filesystem::path& skidBank,
                                  bool vehicleFlag,int cellCallLevel,std::string& error) {
    try {
        auto next=std::make_unique<State>();
        std::ifstream manifest(platform::BundledAssetPath("manifests/player-sound.txt"));
        if(!manifest)throw std::runtime_error("cannot open player sound manifest");
        std::filesystem::path map;unsigned routes=0;std::string line;
        while(std::getline(manifest,line)) {
            std::istringstream row(line);std::string key,path;if(!(row>>key)||key.starts_with('#'))continue;
            if(key=="routing") {
                unsigned bit,value;if(!(row>>std::dec>>bit>>std::hex>>value)||bit>=18||(routes&(1u<<bit)))throw std::runtime_error("invalid player sound channel routing");
                next->routing[bit]=value;routes|=1u<<bit;
            } else {
                if(!(row>>path))throw std::runtime_error("invalid player sound asset reference");
                if(key=="stitch-package")next->package=root/path;
                else if(key=="stitch-bank")next->bank=root/path;
                else if(key=="mixmap")map=root/path;
                else if(key=="camera-bank"){} // The independent Common FX owner loads this bank.
                else throw std::runtime_error("unknown player sound manifest field");
            }
        }
        if(routes!=(1u<<18)-1||map.empty()||next->package.empty()||next->bank.empty())throw std::runtime_error("incomplete player sound manifest");
        if(!next->output.Load(map,0x400200d0u,error))return false;
        if(!next->nitrousPitch.LoadPitch(map,0x40020050u,error))return false;
        if(!next->skidOutput.Load(map,0x40020070u,error) ||
           !next->commonOutput.Load(map,0x40000040u,error))return false;
        next->skidBank=skidBank;
        auto numeric=next->output.NumericInputs();
        const auto pitchInputs=next->nitrousPitch.NumericInputs();numeric.insert(numeric.end(),pitchInputs.begin(),pitchInputs.end());
        // CARSFX_Shift4D9F60 drives this actual PlayerCar NOS envelope.
        numeric.push_back(0xb2023015u);
        const auto skidInputs=next->skidOutput.NumericInputs();
        numeric.insert(numeric.end(),skidInputs.begin(),skidInputs.end());
        const auto commonInputs=next->commonOutput.NumericInputs();
        numeric.insert(numeric.end(),commonInputs.begin(),commonInputs.end());
        auto spatial=next->output.SpatialInputs();
        const auto skidSpatial=next->skidOutput.SpatialInputs();
        spatial.insert(spatial.end(),skidSpatial.begin(),skidSpatial.end());
        const auto commonSpatial=next->commonOutput.SpatialInputs();
        spatial.insert(spatial.end(),commonSpatial.begin(),commonSpatial.end());
        if(!next->inputs.Load(map,numeric,spatial,error))return false;
        next->physicalFlag=vehicleFlag?32767:0;next->cellCallLevel=cellCallLevel;
        state_=std::move(next);error.clear();return true;
    } catch(const std::exception& e){error=e.what();return false;}
}
bool NativePlayerSoundAudio::Attach(std::shared_ptr<NativeSirenPlaybackAdapter> spatial,std::string& error) {
    auto& s=*state_;if(!spatial){error="missing player sound spatial/RNG owner";return false;}
    if(!s.bottom.Load(s.package,s.bank,[spatial](unsigned range) {
        const auto result=spatial->GameRandomBelow(range);
        if(!result)throw std::runtime_error("retired player sound RNG owner");
        return *result;
    },error))return false;
    if(!s.skid.Load(s.skidBank,platform::BundledAssetPath("manifests/player-skid.txt"),error))return false;
    s.spatial=std::move(spatial);s.loaded=true;error.clear();return true;
}
void NativePlayerSoundAudio::SetVolumes(std::span<const float,7> gains,unsigned spatialEnabled) {
    state_->spatialEnabled=spatialEnabled!=0;
    for(unsigned i=0;i<7;++i)state_->settings.levels[i]=gains[i];
}
void NativePlayerSoundAudio::ChannelFlag(bool enable,unsigned bit) {
    auto& s=*state_;if(bit>=18)return;
    const unsigned one=1u<<bit;if(enable)s.requested|=one;else s.requested&=~one;
    s.collected=0;for(unsigned i=0;i<18;++i)if(s.requested&(1u<<i))s.collected|=s.routing[i];
}
bool NativePlayerSoundAudio::Update(float seconds,const car::DrivingState& car,
                                   const NativePlayerSoundFrame& frame,unsigned& azimuth,std::string& error) {
    auto& s=*state_;if(!s.loaded)return true;
    struct Restore {platform::NativeFpMode previous=platform::NativeFpMode::Capture();~Restore(){previous.Apply();}} restore;
    platform::NativeFpMode::ApplyDeviceMode();
    try {
        const auto position=s.spatial->CarPosition(car);
        if(!position&&!s.paused)throw std::runtime_error("missing live player sound position");
        if(position)azimuth=(*position)[3]&65535u;
        const auto rear=s.spatial->RearPosition(car);
        if(!rear&&!s.paused)throw std::runtime_error("missing live player rear sound position");
        struct Levels {
            State& state;
            MasterVolumeSettings* Settings(){return &state.settings;}
            void Publish(unsigned slot,int value){state.master[slot]=value;}
        } levels{s};
        PublishMasterVolumeChannels(levels);
        // UpdateModeFlags4B59F0 publishes this exact gate to Global8.
        s.master[8]=frame.mode==10?32767:0;
        if((s.previousMode==10)!=(frame.mode==10)) {
            if(!frame.breaker)throw std::runtime_error("missing player sound breaker delivery");
            if(!frame.breaker(frame.mode==10,error))return false;
        }
        // SFXObj_Speech4DDC00 compares request id0xCC (cell call), independently
        // of IsPlaying(module1). Police descriptor0x66 is a different request.
        const bool cell=frame.speechRequest==0xccu;
        // PublishEventLevel copies the last authored request level to slot3;
        // retiring a request does not replace that held publication with zero.
        if(frame.speechRequest)s.speech[3]=cell?s.cellCallLevel:frame.speechLevel;
        s.speech[4]=cell?32767:0;s.speech[0]=frame.speechStreamPlaying&&!cell?32767:0;
        // PhysicsObject_OnService6696E0 packet+44 publishes IBody+24's
        // linear velocity. WorldBodyConn768850 permutes it into record+40;
        // CarSoundConn4B1745 copies that view to the 4D5BD0 input at+50.
        PhysicsSoundTelemetry physical{};
        physical.velocity[0]=car.velocity[2];physical.velocity[1]=-car.velocity[0];physical.velocity[2]=car.velocity[1];
        struct Velocity {
            const PhysicsSoundTelemetry& telemetry;
            std::array<int,4>& output;
            const PhysicsSoundTelemetry& Telemetry(){return telemetry;}
            void Publish(unsigned slot,int value){output[slot]=value;}
        } velocity{physical,s.physics};
        PackPhysicsSoundVelocity(velocity);
        if(seconds>0&&!s.paused)s.physicsGear=PhysicsSoundGearLevel(s.physicsGear,car.gear);
        // This is the player owner: VehicleSoundState::Initialize kind0.
        // Script requests are retained source fields, consumed by the kernel;
        // a collision/landing is never substituted for a script request.
        s.bottom.UpdatePhysics(car,seconds,false,s.bottomRequest,s.bottomStrength);
        // Wheel/Skid Update and its immediate publication precede MixMap4E4040.
        // It intentionally reads the preceding packed pass.
        if(seconds>0&&!s.paused) {
            if(!frame.wheels)throw std::runtime_error("missing live player wheel sound publication");
            s.skid.SetSpatialEnabled(s.spatialEnabled);
            s.skid.UpdateSource(car,*frame.wheels);
        }
        const auto raw=[&](unsigned key){return s.Raw(key,frame);};
        if(!s.inputs.Advance(seconds,raw,position,0,error,rear))return false;
        if(position&&!s.output.Update(true,[&](unsigned key){return s.inputs.Read(key);},
                [&](unsigned key){return s.inputs.Position(key);},error))return false;
        if(!s.nitrousPitch.Update(true,[&](unsigned key){return s.inputs.Read(key);},{},error))return false;
        if(position&&rear&&!s.skidOutput.Update(true,[&](unsigned key){return s.inputs.Read(key);},
                [&](unsigned key){return s.inputs.Position(key);},error))return false;
        if(!s.commonOutput.Update(true,[&](unsigned key){return s.inputs.Read(key);},
                [&](unsigned key){return s.inputs.Position(key);},error))return false;
        s.skid.SetPacked(s.skidOutput.Packed());
        s.bottom.SetVolumeEnabled(s.spatialEnabled);
        const auto packed=s.output.Packed();s.bottom.Publish(std::span<const unsigned,2>(packed.data(),2));
        s.previousMode=frame.mode;error.clear();return true;
    } catch(const std::exception& e){error=e.what();return false;}
}
int NativePlayerSoundAudio::CommonCameraLevel() const {
    return int(state_->commonOutput.Packed()[0]&32767u);
}
unsigned NativePlayerSoundAudio::NitrousPitchCents() const {
    return state_->nitrousPitch.Packed()[1]>>16;
}
void NativePlayerSoundAudio::Render(std::span<short> output,unsigned rate) {
    auto& s=*state_;if(!s.loaded||s.paused||!rate)return;
    for(std::size_t frame=0;frame<output.size()/2;) {
        if(s.untilUpdate<=0){
            s.bottom.AdvancePlayers();
            s.skid.Advance([&]{
                const auto random=s.spatial->AudioRandom();
                if(!random)throw std::runtime_error("retired Skid AEMS RNG owner");
                return *random;
            });
            s.untilUpdate+=.02*rate;
        }
        const auto count=std::min(output.size()/2-frame,std::size_t(std::ceil(s.untilUpdate)));
        s.bottom.Render(output.subspan(frame*2,count*2),rate);
        s.skid.Render(output.subspan(frame*2,count*2),rate);frame+=count;s.untilUpdate-=count;
    }
}
void NativePlayerSoundAudio::Pause(bool paused){state_->paused=paused;state_->bottom.SetPaused(paused);state_->skid.Pause(paused);}
}
