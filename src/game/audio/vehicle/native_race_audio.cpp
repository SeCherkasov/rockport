#include "game/audio/vehicle/native_race_audio.h"
#include "game/audio/controllers/engine_sound_computation.h"
#include "game/audio/vehicle/native_siren_playback_adapter.h"
#include "game/audio/vehicle/native_helicopter_audio.h"
#include "game/audio/vehicle/native_nitrous_audio.h"
#include "game/audio/vehicle/native_player_engine_audio.h"
#include "game/audio/output/native_pcm_output.h"
#include "game/attrib/images/native_attribute_access.h"
#include "game/car/vehicles/native_driving_vehicle.h"
#include "game/audio/vehicle/hybrid_sound_computation.h"
#include "game/audio/vehicle/native_engine_graph.h"
#include "game/audio/vehicle/native_siren_playback.h"
#include "game/audio/vehicle/native_siren_stereo.h"
#include "game/audio/vehicle/aems_engine_computation.h"
#include "game/audio/curves/gain_curve_tables.h"
#include "core/hash.h"
#include "game/audio/speech/native_speech_request_level.h"
#include "game/audio/codec/native_eaxa_predictor.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <deque>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <vector>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#else
#include <SDL2/SDL.h>
#endif

namespace nfs::audio {
namespace {
using Bytes=std::span<const std::uint8_t>;
std::uint32_t Word(Bytes b,std::size_t p) {
    return unsigned(b[p])|(unsigned(b[p+1])<<8)|(unsigned(b[p+2])<<16)|(unsigned(b[p+3])<<24);
}
std::filesystem::path Resource(std::filesystem::path root,std::string_view path) {
    for(const auto& component:std::filesystem::path(path)) {
        auto exact=root/component;
        std::error_code ec;
        if(!std::filesystem::exists(exact,ec)) {
            auto fold=[](std::string v){for(char& c:v)if(c>='A'&&c<='Z')c+='a'-'A';return v;};
            const auto name=fold(component.string());
            for(std::filesystem::directory_iterator it(root,ec),end;!ec&&it!=end;it.increment(ec))
                if(fold(it->path().filename().string())==name){exact=it->path();break;}
        }
        root=std::move(exact);
    }
    return root;
}
short Quantize(float value) {
    return static_cast<short>(std::clamp(std::nearbyint(value),-32768.0f,32767.0f));
}
// Native Ginsu2 data (4E1280), EA-XA 19-byte PCM blocks (4E1070), and
// cycle-aligned sample mapping (4E1350/4E1410/4E14C0/4E15E0).
struct GinBank {
    float minimumRpm=0,maximumRpm=0;
    unsigned rate=0;
    std::vector<int> rpmSamples,cycles;
    std::vector<short> pcm;
    bool Load(const std::filesystem::path& path,std::string& error) {
        std::ifstream file(path,std::ios::binary);
        if(!file){error="cannot open Ginsu engine bank: "+path.string();return false;}
        std::vector<std::uint8_t>b{std::istreambuf_iterator<char>(file),{}};
        if(b.size()<32 || std::memcmp(b.data(),"Gnsu2",5)!=0){error="invalid Ginsu2 engine bank";return false;}
        minimumRpm=std::bit_cast<float>(Word(b,8));maximumRpm=std::bit_cast<float>(Word(b,12));
        const auto ramps=Word(b,16),count=Word(b,20),samples=Word(b,24);rate=Word(b,28);
        const auto tables=(std::size_t(ramps)+count+2)*4;
        if(!std::isfinite(minimumRpm)||!std::isfinite(maximumRpm)||minimumRpm<=0||maximumRpm<=minimumRpm ||
           !ramps||count<2||!samples||!rate||rate>192000||tables>b.size()-32 ||
           (std::size_t(samples)+31)/32>(b.size()-32-tables)/19){error="invalid Ginsu2 tables";return false;}
        for(unsigned i=0;i<=ramps;++i)rpmSamples.push_back(int(Word(b,32+i*4)));
        for(unsigned i=0;i<=count;++i)cycles.push_back(int(Word(b,32+(ramps+1+i)*4)));
        // RPM bins follow increasing engine RPM, but their PCM positions run
        // backwards in an authored deceleration recording. 4E1350 interpolates
        // either direction; only the cycle-position search needs sorted data.
        const auto validSample=[&](int value){return value>=0&&std::size_t(value)<samples;};
        if(!std::is_sorted(cycles.begin(),cycles.end()) || cycles.front()<0 || cycles.back()>=int(samples) ||
           !std::all_of(rpmSamples.begin(),rpmSamples.end(),validSample)) {
            error="invalid Ginsu2 sample positions";return false;
        }
        constexpr float coefficients[]{0,0.9375f,1.796875f,1.53125f,0,0,-0.8125f,-0.859375f,
                                       0,4096,8192,12288,16384,20480,24576,28672,-32768,-28672,-24576,-20480};
        const auto data=32+tables;
        pcm.reserve(samples);
        math::WithPrecision([&]<class Real> {
        for(std::size_t block=0;pcm.size()<samples;++block) {
            const auto p=data+block*19;
            float lead=float((b[p]&0xf0)+int(std::int8_t(b[p+1]))*256);
            float across=float((b[p+2]&0xf0)+int(std::int8_t(b[p+3]))*256);
            pcm.push_back(Quantize(lead));if(pcm.size()<samples)pcm.push_back(Quantize(across));
            const unsigned predictor=b[p]&15,scale=b[p+2]&15;
            const float first=coefficients[predictor],second=coefficients[predictor+4];
            auto residual=[&](unsigned v){return scale<13?math::NativeLdexp(float(v<8?int(v):int(v)-16),12-int(scale)):0.0f;};
            for(unsigned i=0;i<15 && pcm.size()<samples;++i) {
                const auto nibble=b[p+4+i];
                detail::GinsuPair<Real>(lead,across,first,second,
                    residual(nibble>>4),residual(nibble&15),i);
                pcm.push_back(Quantize(lead));if(pcm.size()<samples)pcm.push_back(Quantize(across));
            }
        }
        });
        return true;
    }
    int AtRpm(float rpm) const {
        const float position=std::clamp((rpm-minimumRpm)/(maximumRpm-minimumRpm),0.0f,1.0f)*float(rpmSamples.size()-1);
        return Interpolate(rpmSamples,position);
    }
    static int Interpolate(const std::vector<int>& table,float position) {
        position=std::clamp(position,0.0f,float(table.size()-1));
        const auto i=std::size_t(position);if(i+1==table.size())return table.back();
        return int(std::nearbyint(float(table[i])+float(table[i+1]-table[i])*(position-float(i))));
    }
    float CyclePosition(int sample) const {
        if(sample<=cycles.front())return 0;
        if(sample>=cycles.back())return float(cycles.size()-1);
        const auto high=std::upper_bound(cycles.begin(),cycles.end(),sample);
        const auto i=std::size_t(high-cycles.begin()-1);
        return float(i)+float(sample-cycles[i])/float(cycles[i+1]-cycles[i]);
    }
    float Period(float position) const {
        position=std::clamp(position,0.0f,float(cycles.size()-1));
        const int end=int(cycles.size()-1),index=std::min(int(position),end-1);
        float a,b;
        if(index<1){a=float(cycles[1]-cycles[0]);b=float(cycles[2]-cycles[0])*.5f;}
        else if(index>=end-1){a=float(cycles[end]-cycles[end-2])*.5f;b=float(cycles[end]-cycles[end-1]);}
        else {a=float(cycles[index+1]-cycles[index-1])*.5f;b=float(cycles[index+2]-cycles[index])*.5f;}
        return a+(position-float(index))*(b-a);
    }
};
// The source cursor stays continuous and only crosses to another recorded
// engine cycle with the original 0.5ms linear crossfade (4E17F0). The 11ms
// blocks and six-block RPM ramp are the native VoiceStream configuration.
struct GinStream {
    GinBank bank;
    int cursor=0,current=0,target=0,owed=0,blocksLeft=1;
    std::vector<short> block;
    double outputCursor=0;
    bool primed=false;
    void Target(float rpm) {
        target=bank.AtRpm(rpm);blocksLeft=6;
        if(!primed){current=cursor=target;owed=int(std::nearbyint(bank.rate*.011f));primed=true;}
    }
    short Sample(int sample) const {return sample>=0&&std::size_t(sample)<bank.pcm.size()?bank.pcm[sample]:0;}
    void Fill() {
        const int size=std::max(1,int(std::nearbyint(bank.rate*.011f)));
        const int fade=std::max(1,int(std::nearbyint(bank.rate*.0005f)));
        block.assign(size,0);
        const float step=float(target-current)/float(std::max(1,blocksLeft));
        const float standing=bank.CyclePosition(current),sampled=bank.CyclePosition(cursor);
        const float period=std::max(1.0f,bank.Period(standing));
        const float span=step/period-float(size)/std::max(1.0f,bank.Period(sampled));
        const float origin=standing-sampled;
        int boundary=0;float fraction=1;
        if(owed<size) {
            const float ratio=float(owed)/float(size),position=ratio*span+origin,whole=span+origin;
            if(std::floor(position)!=std::floor(whole)) {
                boundary=int(position<whole?std::ceil(position):std::floor(position));
                if(span!=0)fraction=(float(boundary)-origin)/span;
            } else if(std::ceil(std::abs(span))<std::abs(position)) {
                boundary=int(position<0?std::ceil(position):std::floor(position));fraction=ratio;
            }
        }
        if(!boundary)fraction=1;
        int head=std::clamp(int(std::nearbyint(float(size)*fraction)),0,size);
        for(int i=0;i<head;++i)block[i]=Sample(cursor+i);
        cursor+=head;owed=std::max(0,owed-head);
        if(boundary) {
            const int moved=GinBank::Interpolate(bank.cycles,float(boundary)+bank.CyclePosition(cursor));
            const int count=fade;
            // Native submission retains the complete crossfade even when it
            // carries past the nominal block; trimming it clicks at a seam.
            block.resize(std::max(size,head+count));
            for(int i=0;i<count;++i) {
                const float ramp=float(i)/float(fade);
                const float from=Sample(cursor+i),to=Sample(moved+i);
                block[head+i]=Quantize((to-from)*ramp+from);
            }
            cursor=moved+count;owed=size-count;
            for(int i=head+count;i<size;++i){block[i]=Sample(cursor++);--owed;}
        }
        current=int(std::nearbyint(float(current)+step));if(blocksLeft>1)--blocksLeft;
    }
    float Next(float rpm,unsigned outputRate) {
        if(!primed)Target(rpm);
        if(block.empty())Fill();
        while(outputCursor>=block.size()){outputCursor-=block.size();Fill();}
        const auto i=std::size_t(outputCursor);
        const float a=block[i],b=i+1<block.size()?block[i+1]:Sample(cursor);
        const float value=a+(b-a)*float(outputCursor-double(i));
        // Ginsu's native pitch correction is 120*sampleRate/CyclePeriod.
        const float recorded=120.0f*float(bank.rate)/std::max(1.0f,bank.Period(bank.CyclePosition(current)+.5f));
        const float pitch=std::clamp(rpm/std::max(1.0f,recorded),.01f,8.0f);
        outputCursor+=double(bank.rate)*pitch/outputRate;
        return value;
    }
};
using Output=NativePcmOutput;
}
struct NativeRaceAudio::State {
    NativeNitrousAudio nitrous;
    float nitrousGain=1;
    NativeEngineGraph memoryGraph;
    NativeSirenPlayback memoryPlayback;
    NativeSirenStereo memoryStereo;
    struct MemorySource final:AemsEngineParameterSource {
        float rpm=0,torque=0;
        math::Calculation BlendReading()override{return rpm;}
        math::Calculation LevelReading()override{return torque;}
    } memorySource;
    struct MemoryServices final:AemsEngineServices {
        State* owner=nullptr;
        bool VolumeEnabled()override{return owner->gain>0;}
        int Publish(AemsEngineNode& node)override {
            std::copy_n(node.parameters,26,owner->memoryParameters.begin());return 0;
        }
    } memoryServices;
    AemsEngineNode memoryNode{};
    AemsEngineRuntime memoryRuntime{};
    std::array<int,26> memoryParameters{};
    std::array<int,2> memoryOutput{};
    // The existing player-engine output is centred and at full local level;
    // the public gain below remains the real master/engine option product.
    std::array<unsigned,3> memoryReadings{0x7fff0000u,0,0x7fff0000u};
    std::array<float,2> memoryRange{};
    unsigned randomCounter[6]{0xf22d0e56u,0x883126e9u,0xc624dd2fu,0x0702c49cu,0x9e353f7du,0x6fdf3b64u};
    double memoryUntilUpdate=0;
    unsigned NextRandom() {
        const unsigned low=randomCounter[4],step=randomCounter[5],first=low+step;
        const unsigned carry=first<step||first<low,running=first+randomCounter[3]+carry,c2=running<randomCounter[3];
        randomCounter[4]=first;randomCounter[3]=running;
        const unsigned next=running+randomCounter[2]+c2,c3=next<randomCounter[2];randomCounter[2]=next;
        const unsigned last=next+randomCounter[1]+c3,c4=last<randomCounter[1];randomCounter[1]=last;randomCounter[0]+=last+c4;
        if(++randomCounter[5]==0&&++randomCounter[4]==0&&++randomCounter[3]==0&&++randomCounter[2]==0&&++randomCounter[1]==0)++randomCounter[0];
        return randomCounter[0];
    }
    void UpdateMemoryVoices() {
        for(unsigned i=0;i<8;++i)if(memoryPlayback.PlayerFinished(i))memoryGraph.PlayerFinished(i);
        const auto players=memoryGraph.Update(memoryParameters,20,[this]{return NextRandom();});
        unsigned i=0;std::string error;
        for(const auto& player:players) {
            const float rate=std::clamp(player.parameters[0],0,65535)/4096.f;
            if(!player.active||rate==0){memoryPlayback.StopPlayer(i++);continue;}
            const auto pan=memoryStereo.Levels(unsigned(player.parameters[3])&65535);
            const float level=float(std::clamp(player.parameters[2],0,32767)>>8)/127.f;
            if(!memoryPlayback.SetPlayer(i++,player.selector,rate,pan[0]*level,pan[1]*level,true,player.restart,error))
                throw std::runtime_error(error);
        }
    }
    NativePlayerSoundAudio playerSound;
    NativePlayerEngineAudio engineSource;
    std::shared_ptr<NativeSirenPlaybackAdapter> sirens;
    std::shared_ptr<NativeHelicopterAudio> helicopter;
    struct Services final : HybridSoundServices {
        float rest=0;int floor=0;
        const float* RestAttribute() override{return &rest;}
        const int* FloorAttribute() override{return &floor;}
    } services;
    std::array<GinStream,2> streams;
    Output output;
    HybridSoundBounds bounds{};
    HybridSoundEngine engine{};
    HybridSoundShape shape{};
    HybridSoundMode mode{};
    HybridSoundVehicle vehicle{};
    HybridSoundRuntime mix{};
    std::array<int,2> hybridOutputs{},compressionOutputs{};
    EngineSoundRuntime compression{};
    float rpm=0,gain=1;
    void PublishRpm(float value) {
        // 4BC91B/4BC944 publish the actual engine RPM pair consumed by
        // HybridMotor4B4CA0, before its sample ring is advanced.
        engine.previousRpm=std::bit_cast<unsigned>(engine.rpm);
        engine.rpm=value;
        rpm=value;
    }
    std::array<float,2> voiceGain{};
    unsigned voices=0;
    int gear=0;
    bool loaded=false,paused=false;
    State() {
        cPathLine::Construct(&compression.compression);
        compression.measures=compressionOutputs.data();
    }
    ~State(){cPathLine::Destroy(&compression.compression);}
    bool AdvanceCompression(float seconds,std::string& error) {
        if(paused||!(seconds>0)||!sirens)return true;
        compression.compressionPending=engine.compressionPending;
        const bool available=sirens->WithGameRandomState([&](unsigned* seed,float) {
            compression.randomSeed=seed;
            struct Clear {unsigned*& pointer;~Clear(){pointer=nullptr;}} clear{compression.randomSeed};
            const unsigned elapsedBits=std::bit_cast<unsigned>(seconds);
            UpdateEngineSoundCompression(compression,elapsedBits);
        });
        if(!available){error="retired player compression sound owner";return false;}
        engine.compressionPending=compression.compressionPending;
        return true;
    }
    bool PublishPlayerSound(float seconds,const car::DrivingState& state,
                            const NativePlayerSoundFrame& frame,std::string& error) {
        unsigned azimuth=0;
        auto supplied=frame;
        supplied.shiftLimit=engineSource.ShiftLimit();
        supplied.engineCompression=compressionOutputs[1];
        if(!playerSound.Update(seconds,state,supplied,azimuth,error))return false;
        if(!paused)nitrous.SetAzimuth(azimuth);
        nitrous.SetPitchCents(playerSound.NitrousPitchCents());
        return true;
    }
};
NativeRaceAudio::NativeRaceAudio():state_(std::make_unique<State>()){}
NativeRaceAudio::~NativeRaceAudio()=default;

bool NativeRaceAudio::Load(const std::filesystem::path& root,std::string_view model,std::string& error) {
    std::string lower(model);for(char& c:lower)if(c>='A'&&c<='Z')c+='a'-'A';
    return Load(root,HashString(lower.c_str()),error);
}
bool NativeRaceAudio::Load(const std::filesystem::path& root,std::uint32_t carKey,std::string& error) {
    return Load(root,carKey,error,nullptr);
}
bool NativeRaceAudio::Load(const std::filesystem::path& root,std::uint32_t carKey,std::string& error,
                           const attrib::NativeDrivingAttributes* live) {
    Stop();auto next=std::make_unique<State>();attrib::NativeAttributeAccess a;
    if(!a.image.Load(Resource(root,"GLOBAL/attributes.bin"),"db",error))return false;
    const auto* car=a.image.Find(HashString("pvehicle"),carKey);
    if(!car){error="missing race audio pvehicle";return false;}
    if(!next->engineSource.Load(a,carKey,live,error))return false;
    const auto vehicleFlag=a.Value(*car,0xeacb7696u,0);
    const auto* cellCall=a.image.Find(0xc593dd47u,HashString("cellcall"));
    if(!cellCall){error="missing authored cell-call speech collection";return false;}
    unsigned count=0;a.Value(*car,0x50eab0e6u,0,&count);
    const int forward=std::clamp(int(a.Number(*car,0xb12ccb69u)),0,4);
    const int back=std::clamp(4-int(a.image.Word(car->base+0x28)),0,4);
    int selected=back>=3?0:back>=1?(forward+back<3?0:1):(forward+back>=3?2:forward+back<1?0:1);
    selected=std::min(selected,int(count)-1);
    if(selected<0){error="missing race engineaudio reference";return false;}
    const auto ref=a.Value(*car,0x50eab0e6u,unsigned(selected));
    const auto* audio=a.image.Find(a.image.Word(ref),a.image.Word(ref+4));
    if(!audio||!a.image.Range(audio->base,0xa8)){error="missing race engineaudio collection";return false;}
    // CARSFX_Nitrous::SetupLoadData4E8620 selects row0 for the player's
    // EaxCar type, initialized to0 by4EB610. Resource names stay in attributes.
    const auto* system=a.image.Find(0xd3c18f03u,0x7e4b0ed2u);
    if(!system){error="missing NOS audiosystem collection";return false;}
    const auto nos=a.Value(*system,0x8aca07f9u,0);
    if(!a.image.Range(nos,16)){error="missing authored NOS asset reference";return false;}
    const auto nosName=a.image.String(a.image.Pointer(nos+12));
    if(nosName.empty()){error="missing authored NOS asset name";return false;}
    if(!next->nitrous.Load(Resource(root,"SOUND/NOS/"+nosName),error))return false;
    // CARSFX_Skid PostSurfaceAttribute4E8810: player selectionIndex starts0.
    const auto skid=a.Value(*system,0xbd6f7135u,0);
    if(!a.image.Range(skid,16)){error="missing authored Skid asset reference";return false;}
    const auto skidName=a.image.String(a.image.Pointer(skid+12));
    if(skidName.empty()){error="missing authored Skid asset name";return false;}
    if(!next->playerSound.Load(root,Resource(root,"SOUND/SKIDS/"+skidName),
            vehicleFlag&&a.image.Range(vehicleFlag,1)&&a.image.bytes[vehicleFlag]!=0,
            NativeSpeechRequestLevel(a,*cellCall),error))return false;
    // StartupGinsu4EDFD0: voice0 is the acceleration bank, voice1 deceleration.
    const std::array<unsigned,2> offsets{0x2c,0x0c};
    next->voices=a.image.Word(audio->base+0x40);
    if(next->voices==0) {
        const auto name=a.image.String(a.image.Pointer(audio->base+0x1c));
        if(name.empty()){error="missing AEMS engine asset name";return false;}
        const auto bank=Resource(root,"SOUND/ENGINE/"+name);
        if(!next->memoryGraph.Load(bank,error)||!next->memoryPlayback.LoadSamples(bank,next->memoryGraph.Samples(),error))return false;
        next->memoryRange={std::bit_cast<float>(a.image.Word(audio->base+0x98)),std::bit_cast<float>(a.image.Word(audio->base+0x9c))};
        next->memoryNode.parameters[0]=std::clamp(int(a.image.Word(audio->base+0x94)),0,99);
        next->memoryNode.parameters[12]=1;
        next->memoryNode.inner=next.get();next->memoryServices.owner=next.get();
        next->memorySource.sourceLevel=32767;next->memorySource.obstruction=0;next->memorySource.airCeiling=32767;
        auto& runtime=next->memoryRuntime;
        runtime.output=next->memoryOutput.data();runtime.readings=next->memoryReadings.data();
        runtime.node=&next->memoryNode;runtime.parameterSource=&next->memorySource;
        runtime.blendRange=next->memoryRange.data();runtime.services=&next->memoryServices;
        runtime.pitchTables={gainCurveStorage.tables.semitoneRatio,gainCurveStorage.tables.centRatio};
        // AEMSEngine4F5C60 advances the independent voice variation by500.
        static int pitchCounter=0;pitchCounter=(pitchCounter+500)%3000;runtime.pitchOffset=pitchCounter-1500;
        PublishAemsEngineParameters(runtime);
        if(!next->output.Open(error))return false;
        next->loaded=true;state_=std::move(next);error.clear();return true;
    }
    if(next->voices!=1&&next->voices!=2){error="unsupported engine Ginsu voice count";return false;}
    for(unsigned i=0;i<next->voices;++i) {
        const auto name=a.image.String(a.image.Pointer(audio->base+offsets[i]));
        if(name.empty()){error="missing engine Ginsu asset name";return false;}
        if(!next->streams[i].bank.Load(Resource(root,"SOUND/ENGINE/"+name),error))return false;
    }
    // HybridMotorController::SetRange4B4B60 maps authored engineaudio fields;
    // +90 is a curve endpoint, not a master volume. Single/dual hybrid mix
    // publishes the actual Ginsu voice levels at +3c/+40 (4EE820/4EEA00).
    auto u=[&](unsigned p){return a.image.Word(audio->base+p);};
    auto f=[&](unsigned p){return std::bit_cast<float>(u(p));};
    next->bounds={u(0x60),u(0x4c),f(0x58),f(0x50),f(0x78),f(0x64),
        f(0x68),f(0x70),f(0x7c),f(0x90),f(0x8c),f(0x88),f(0x48),f(0x80),f(0x6c),
        u(0x84),u(0x74),u(0x5c),u(0xa0),f(0x98),f(0x9c)};
    if(!(next->bounds.firstSpan>0&&next->bounds.secondSpan>0)){
        error="invalid authored engine mix range";return false;
    }
    next->services.rest=std::bit_cast<float>(a.Number(*audio,0x38afe02eu));
    next->services.floor=int(a.Number(*audio,0xe3836473u));
    next->engine.volume=32767;next->engine.ceiling=32767;
    next->engine.volumeScale=next->engine.redlineScale=1;
    next->vehicle.bounds=&next->bounds;next->vehicle.mixMode=int(next->voices);
    next->mix.engine=&next->engine;next->mix.shape=&next->shape;next->mix.mode=&next->mode;
    next->mix.vehicle=&next->vehicle;next->mix.services=&next->services;
    next->mix.output=next->hybridOutputs.data();
    SetHybridSoundRange(next->mix);
    // HybridMotorController 4B4A20 starts its four-sample RPM-delta ring
    // full of zeroes; 4B4CA0 records and averages each subsequent delta.
    next->mix.samples.Initialize(4);
    next->mix.samples.Flush(0);
    if(!next->output.Open(error))return false;
    next->loaded=true;state_=std::move(next);error.clear();return true;
}
void NativeRaceAudio::Render(std::span<std::int16_t> stereo,unsigned sampleRate) {
    auto& s=*state_;std::fill(stereo.begin(),stereo.end(),0);
    if(!s.loaded||s.paused||!sampleRate)return;
    if(s.voices==0) {
        for(std::size_t frame=0;frame<stereo.size()/2;) {
            if(s.memoryUntilUpdate<=0){s.UpdateMemoryVoices();s.memoryUntilUpdate+=double(sampleRate)*.02;}
            const auto count=std::min(stereo.size()/2-frame,std::size_t(std::ceil(s.memoryUntilUpdate)));
            auto block=stereo.subspan(frame*2,count*2);s.memoryPlayback.Render(block,sampleRate);
            for(auto& sample:block)sample=Quantize(sample*s.gain);
            frame+=count;s.memoryUntilUpdate-=count;
        }
        if(s.sirens)s.sirens->Render(stereo,sampleRate,1);
        if(s.helicopter)s.helicopter->Render(stereo,sampleRate);
        s.nitrous.Render(stereo,sampleRate,s.nitrousGain);
        s.playerSound.Render(stereo,sampleRate);
        return;
    }
    const bool engineAudible=std::isfinite(s.rpm)&&s.rpm>0;
    for(std::size_t i=0;i+1<stereo.size();i+=2) {
        float value=0;
        for(unsigned voice=0;engineAudible&&voice<s.voices;++voice)value+=s.streams[voice].Next(s.rpm,sampleRate)*s.voiceGain[voice];
        const auto sample=Quantize(value*s.gain);
        stereo[i]=stereo[i+1]=sample;
    }
    if(s.sirens)s.sirens->Render(stereo,sampleRate,1);
        if(s.helicopter)s.helicopter->Render(stereo,sampleRate);
    s.nitrous.Render(stereo,sampleRate,s.nitrousGain);
    s.playerSound.Render(stereo,sampleRate);
}
bool NativeRaceAudio::Update(float seconds,const car::DrivingState& state,const car::DrivingControls& controls,
                              const NativePlayerSoundFrame& frame,std::string& error) {
    auto& s=*state_;
    if(s.loaded&&!s.paused) {
        if(!s.AdvanceCompression(seconds,error))return false;
        if(!frame.engine){error="missing live player IEngine sound publication";return false;}
        if(!s.engineSource.Update(seconds,state,*frame.engine,controls,error,
                std::bit_cast<float>(s.compression.compression.field_74)))return false;
    }
    if(s.loaded&&!s.PublishPlayerSound(seconds,state,frame,error))return false;
    if(!s.loaded||s.paused)return true;
    s.nitrous.Update(state.nitrousActive);
    s.PublishRpm(s.engineSource.Rpm());
    s.engine.previousRpm=s.engineSource.PreviousRpm();
    s.engine.volume=s.engineSource.Volume();
    s.shape.kind=s.engineSource.ShiftState();s.shape.phase=s.engineSource.EnteredState();
    s.gear=state.gear;
    if(s.voices==0) {
        s.memorySource.rpm=s.rpm;s.memorySource.torque=s.engineSource.Torque();
        s.memorySource.sourceLevel=s.engineSource.Volume();
        PublishAemsEngineParameters(s.memoryRuntime);
        while(s.output.Queued()<3528) {
            std::vector<short> pcm(882);Render(pcm,44100);
            if(!s.output.Submit(std::move(pcm)))break;
        }
        return true;
    }
    s.engine.controlReading=s.engineSource.Torque();
    s.vehicle.counter=s.engineSource.PhysicalRpm();
    FeedHybridSoundSamples(s.mix);
    const float blend=(std::clamp(s.rpm,1000.0f,10000.0f)-1000.0f)/9000;
    s.mix.field_b8=s.bounds.levelFrom+(s.bounds.levelTo-s.bounds.levelFrom)*blend;
    s.vehicle.gear=static_cast<unsigned char>(std::clamp(s.gear,0,255));
    if(s.voices==1)UpdateHybridSoundSingleMix(s.mix);else UpdateHybridSoundDualMix(s.mix);
    if(s.sirens&&seconds>0) {
        s.vehicle.velocity[0]=state.velocity[2];s.vehicle.velocity[1]=-state.velocity[0];s.vehicle.velocity[2]=state.velocity[1];
        if(frame.wheels)for(unsigned i=0;i<4;++i)s.vehicle.grounded[i]=frame.wheels->wheels[i].grounded;
        if(!s.sirens->WithGameRandomState([&](unsigned* seed,float clock) {
            s.mix.randomSeed=seed;s.mix.soundClock=&clock;
            struct Clear {HybridSoundRuntime& mix;~Clear(){mix.randomSeed=nullptr;mix.soundClock=nullptr;}} clear{s.mix};
            // HybridMotor4BDC30 supplies the next Engine4BC9B0 compression pass.
            UpdateHybridSoundMixerOutputs(s.mix);
        })) {error="retired hybrid mixer sound owner";return false;}
    }
    s.voiceGain[0]=float(std::clamp(s.mix.field_3c>>8,0,127))/127;
    s.voiceGain[1]=float(std::clamp(s.mix.field_40>>8,0,127))/127;
    for(unsigned voice=0;voice<s.voices;++voice)s.streams[voice].Target(s.rpm);
    while(s.output.Queued()<3528) {
        std::vector<short> pcm(882);Render(pcm,44100);
        if(!s.output.Submit(std::move(pcm)))break;
    }
    error.clear();return true;
}
bool NativeRaceAudio::UpdatePlayerSound(float seconds,const car::DrivingState& state,
                                       const NativePlayerSoundFrame& frame,std::string& error) {
    auto& s=*state_;if(!s.loaded)return true;
    if(!s.AdvanceCompression(seconds,error))return false;
    return s.PublishPlayerSound(seconds,state,frame,error);
}
bool NativeRaceAudio::AttachSirenPlayback(std::shared_ptr<NativeSirenPlaybackAdapter> playback,std::string& error){
    if(!state_->playerSound.Attach(playback,error))return false;
    state_->sirens=std::move(playback);return true;
}
void NativeRaceAudio::SetPlayerSoundSettings(std::span<const float,7> gains,unsigned spatialEnabled){state_->playerSound.SetVolumes(gains,spatialEnabled);}
int NativeRaceAudio::CommonCameraLevel()const{return state_->playerSound.CommonCameraLevel();}
void NativeRaceAudio::ChannelFlag(bool enable,unsigned bit){state_->playerSound.ChannelFlag(enable,bit);}
void NativeRaceAudio::AttachHelicopterPlayback(std::shared_ptr<NativeHelicopterAudio> playback){state_->helicopter=std::move(playback);}
void NativeRaceAudio::SetVolume(float gain){
    auto& s=*state_;const float wanted=std::isfinite(gain)?std::clamp(gain,0.0f,1.0f):0;
    if(s.gain!=wanted){s.gain=wanted;s.output.Pause(s.paused);}
}
void NativeRaceAudio::SetNitrousVolume(float gain){state_->nitrousGain=std::isfinite(gain)?std::clamp(gain,0.f,1.f):0;}
void NativeRaceAudio::Pause(bool paused){auto& s=*state_;if(s.paused!=paused){s.paused=paused;s.output.Pause(paused);s.playerSound.Pause(paused);}}
bool NativeRaceAudio::Loaded()const{return state_->loaded;}
void NativeRaceAudio::Stop(){state_=std::make_unique<State>();}
}
