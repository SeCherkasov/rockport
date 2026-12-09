#include "native_helicopter_audio.h"
#include "native_helicopter_graph.h"
#include "native_siren_mix.h"
#include "native_siren_playback.h"
#include "native_siren_stereo.h"
#include "game/audio/vehicle/helicopter_sound_computation.h"
#include "game/audio/curves/gain_curve.h"
#include "game/audio/curves/gain_curve_tables.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "platform/fp_environment.h"
#include "game/math/vectors/spanvector.h"
#include <algorithm>
#include <bit>
#include <chrono>
#include <cmath>
#include <fstream>
#include <mutex>
#include <stdexcept>
namespace nfs::audio {
namespace {
std::array<float,3> Audio(const float* p){return {p[2],-p[0],p[1]};}
// MAPOUTPUT child5, output records0/1 actually consumed by FX_Helicopter.
// The other records belong to the separate rotor-wash/turbulence owners.
class HelicopterMix {
    std::vector<std::array<unsigned,6>> curves_;
    NativeSirenMix::Spatial spatial_;
    std::array<std::vector<unsigned>,2> descriptors_;
    std::array<int,2> seed_{};
    unsigned sfxHeader_=0,sfxParameters_=0;
public:
    bool Load(const std::filesystem::path& path,std::string& error){
        try {
            std::ifstream file(path,std::ios::binary);std::vector<unsigned char>b{std::istreambuf_iterator<char>(file),{}};
            const auto word=[&](unsigned p){if(p>b.size()||b.size()-p<4)throw std::runtime_error("truncated helicopter MixMap");return unsigned(b[p])|unsigned(b[p+1])<<8|unsigned(b[p+2])<<16|unsigned(b[p+3])<<24;};
            if(word(4)<=5)throw std::runtime_error("missing helicopter MixMap");
            const unsigned directory=word(8),main=word(directory),heli=word(directory+20);
            if((word(heli)&65535)!=5)throw std::runtime_error("invalid helicopter MixMap class");
            const unsigned spatial=heli+word(heli+8);if(word(spatial)!=1)throw std::runtime_error("unsupported helicopter spatial layout");
            const unsigned count=(word(spatial+16)>>24)&15;curves_.clear();
            for(unsigned i=0;i<count;++i){auto&c=curves_.emplace_back();for(unsigned k=0;k<6;++k)c[k]=word(spatial+20+i*24+k*4);}
            unsigned record=heli+word(heli+16)+16,output=heli+word(heli+20);
            for(unsigned i=0;i<2;++i){
                const unsigned inputs=(word(record)>>16)&255,outputs=word(output)&31;
                if(((word(record)>>24)&15)!=i)throw std::runtime_error("unsupported helicopter output record");
                // The authored inputs are spatial0 + subchannel0/1, followed
                // by UVES/IG envelope inputs. Untriggered envelopes are zero.
                if(word(record+12)!=0x90050000u||word(record+16)!=(0x30050000u+i))throw std::runtime_error("unsupported helicopter output inputs");
                seed_[i]=std::int16_t(word(record+4)>>16);descriptors_[i].clear();
                for(unsigned n=0;n<outputs;++n)descriptors_[i].push_back(word(output+4+n*4));
                record+=12+inputs*4;output+=4+outputs*4;
            }
            // Subchannel0 includes the main SFX master-volume note. Its
            // remaining authored contributions are currently idle envelopes.
            unsigned note=main+word(main+4)+16;
            for(unsigned i=0;i<3;++i)note+=8+((word(note+4)>>16)&31)*4;
            sfxHeader_=word(note);sfxParameters_=word(note+4);return true;
        }catch(const std::exception&e){error=e.what();return false;}
    }
    std::array<unsigned,16> Update(std::array<unsigned,16>& position,std::span<const float,7> gains){
        NativeSirenMix::EvaluateSpatial(spatial_,curves_,position,0);
        const int raw=math::WithPrecision([&]<class Real>{
            const auto R=[](math::Calculation x){return math::RoundCalculation<Real>(x);};
            const int master=math::IntegerConversion::ToInt32(R(math::Calculation(gains[0])*32767));
            const auto factor=R(math::Calculation(SampleGainCurve(1,master,0))*.00003051851f);
            return math::IntegerConversion::ToInt32(R(R(1-R(R(math::Calculation(gains[4])*gains[0])*factor))*32767));
        });
        const int sample=SampleGainCurve((sfxHeader_>>24)&15,raw,0),initial=std::int16_t(sfxParameters_);
        const unsigned fall=32767-Lookup_4e4120(initial>=0?-initial:initial);
        const int sfx=LookupPatternDecibels(32767u-unsigned(std::bit_cast<int>(unsigned(32767-sample)*fall)>>15))+std::max(initial,0);
        std::array<unsigned,16> packed{};
        for(unsigned kind=0;kind<2;++kind)for(unsigned d:descriptors_[kind]){
            const unsigned slot=(d>>26)&31,index=(d>>21)&31;const int trim=std::int16_t(d);
            int value;
            if(kind==0)value=(d&0x80000000u)?int(spatial_.angle&65535):Lookup_4e4120(std::clamp(sfx+seed_[0]+trim+(index==0?spatial_.attenuationDb:0),-10000,0));
            else {const int sum=seed_[1]+spatial_.pitch+trim;value=sum< -4800?0:std::min(sum,2400);}
            const unsigned shift=(slot&1)*16;
            packed[slot/2]=(packed[slot/2]&~(65535u<<shift))|((unsigned(value)&65535)<<shift);
        }
        return packed;
    }
};
}
struct NativeHelicopterAudio::State final:VehicleEffectServices {
    NativeHelicopterGraph graph;NativeSirenPlayback pcm;NativeSirenStereo stereo;HelicopterMix mix;
    std::filesystem::path bank;std::mutex mutex;bool loaded=false,active=false;
    std::array<float,7> gains{1,1,1,1,1,1,1};
    VehicleEffectVoice voice{};
    HelicopterSoundOwner owner{};HelicopterControllerRuntime controller{};
    float listenerPoints[2][4]{};int listenerCount=1;
    ListenerSelectionTarget listener{};ListenerSelectionTarget* targets[2]{&listener,nullptr};
    unsigned dirty=0;std::array<unsigned,16> levels{};
    HelicopterEffectRuntime effect{};double untilUpdate=0;
    unsigned counter[6]{0xf22d0e56u,0x883126e9u,0xc624dd2fu,0x0702c49cu,0x9e353f7du,0x6fdf3b64u};
    bool VolumeEnabled()override{return true;}
    int AttributeWeight()override{return 0;}
    VehicleEffectVoice* Allocate(VehicleEffectKind)override{return &voice;}
    int Submit(VehicleEffectKind,VehicleEffectVoice& v)override{v.inner=this;return 0;}
    void Request(VehicleEffectKind)override{}
    unsigned ReadClaims(VehicleEffectVoice&)override{return 1;}
    void Publish(VehicleEffectKind,VehicleEffectVoice&)override{}
    void Release(VehicleEffectVoice*)override{}
    unsigned Random(){
        const unsigned low=counter[4],step=counter[5],first=low+step,carry=first<step||first<low;
        const unsigned running=first+counter[3]+carry,c2=running<counter[3];counter[4]=first;counter[3]=running;
        const unsigned next=running+counter[2]+c2,c3=next<counter[2];counter[2]=next;
        const unsigned last=next+counter[1]+c3,c4=last<counter[1];counter[1]=last;counter[0]+=last+c4;
        if(++counter[5]==0&&++counter[4]==0&&++counter[3]==0&&++counter[2]==0&&++counter[1]==0)++counter[0];return counter[0];
    }
    void Tick(){
        for(unsigned i=0;i<13;++i)if(pcm.PlayerFinished(i))graph.PlayerFinished(i);
        const auto players=graph.Update(std::span<const int,12>(voice.parameters),20,[this]{return Random();});
        unsigned i=0;std::string error;
        for(const auto&p:players){
            const float rate=std::clamp(p.parameters[0],0,65535)/4096.f;
            if(!p.active||rate==0){pcm.StopPlayer(i++);continue;}
            const auto pan=stereo.Levels(unsigned(p.parameters[3])&65535);
            const float gain=float(std::clamp(p.parameters[2],0,32767)>>8)/127.f;
            if(!pcm.SetPlayer(i++,p.selector,rate,pan[0]*gain,pan[1]*gain,false,p.restart,error))throw std::runtime_error(error);
        }
    }
};
NativeHelicopterAudio::NativeHelicopterAudio():state_(std::make_unique<State>()){}
NativeHelicopterAudio::~NativeHelicopterAudio()=default;
bool NativeHelicopterAudio::Load(const std::filesystem::path& root,std::string& error){
    auto s=std::make_unique<State>();s->bank=root/"SOUND/IG_GLOBAL/FX_Helicopter_MB.abk";
    if(!s->graph.Load(s->bank,error)||!s->pcm.LoadSamples(s->bank,s->graph.Samples(),error)||!s->mix.Load(root/"SOUND/MIXMAPS/MAPOUTPUT.mxb",error))return false;
    const auto ticks=unsigned(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
    for(auto&word:s->counter)word+=ticks;
    s->controller.owner=&s->owner;s->controller.listeners={&s->listenerCount,s->listenerPoints,s->listenerPoints,s->targets};
    s->listener.position=s->listenerPoints[0];
    s->effect.helicopter=&s->controller.frame;s->effect.levels=s->levels.data();s->effect.dirty=&s->dirty;s->effect.services=s.get();
    s->effect.pitchTables={gainCurveStorage.tables.semitoneRatio,gainCurveStorage.tables.centRatio};
    s->effect.initial[7]=16000;CreateHelicopterEffectVoice(s->effect);
    s->loaded=true;state_=std::move(s);return true;
}
void NativeHelicopterAudio::SetVolumes(std::span<const float,7> gains){std::lock_guard lock(state_->mutex);std::copy(gains.begin(),gains.end(),state_->gains.begin());}
bool NativeHelicopterAudio::Update(bool active,const float pose[16],const float velocity[3],
        const float listener[3],std::array<unsigned,16> position,std::string& error){
    auto&s=*state_;std::lock_guard lock(s.mutex);if(!s.loaded)return true;
    if(active&&!s.active){if(!s.graph.Load(s.bank,error))return false;s.untilUpdate=0;}
    if(!active&&s.active)s.pcm.Stop();s.active=active;s.owner.active=active?1:0;
    if(active){
        const auto point=Audio(pose+12),axis=Audio(pose),speed=Audio(velocity),other=Audio(listener);
        std::copy(point.begin(),point.end(),s.owner.position);std::copy(axis.begin(),axis.end(),s.owner.axis);std::copy(speed.begin(),speed.end(),s.owner.velocity);
        std::copy(other.begin(),other.end(),s.listenerPoints[0]);
        // HeliSoundConn4B1A10 publishes Length(position) at +70, rather than
        // velocity magnitude. SFXCTL4BFA30 consumes this exact level field.
        s.owner.level=math::StoreCalculation32(math::Length3(point.data()));
        s.levels=s.mix.Update(position,s.gains);
    }
    UpdateHelicopterController(s.controller);UpdateHelicopterEffect(s.effect);return true;
}
void NativeHelicopterAudio::Render(std::span<std::int16_t> output,unsigned rate){
    auto&s=*state_;std::lock_guard lock(s.mutex);if(!s.loaded||!s.active||!rate)return;
    const auto previous=platform::NativeFpMode::Capture();platform::NativeFpMode::ApplyDeviceMode();
    try{
        for(std::size_t frame=0;frame<output.size()/2;){
            if(s.untilUpdate<=0){s.Tick();s.untilUpdate+=.02*rate;}
            const auto count=std::min(output.size()/2-frame,std::size_t(std::ceil(s.untilUpdate)));
            s.pcm.Render(output.subspan(frame*2,count*2),rate);frame+=count;s.untilUpdate-=count;
        }
    }catch(...){previous.Apply();throw;}
    previous.Apply();
}
}
