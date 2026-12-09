#include "native_nitrous_audio.h"
#include "native_nitrous_graph.h"
#include "native_siren_playback.h"
#include "native_siren_stereo.h"
#include "nitrous_sound_computation.h"
#include "game/audio/curves/gain_curve_tables.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <stdexcept>
namespace nfs::audio {
struct NativeNitrousAudio::State final:NitrousSoundServices {
    struct Voice {NitrousVoice node{};NativeNitrousGraph graph;NativeSirenPlayback pcm;bool active=false;};
    std::array<Voice,2> voices;
    NativeSirenStereo stereo;
    NitrousSoundRuntime runtime{};
    NitrousVehicle vehicle{};
    std::array<unsigned,3> packed{0x7fff0000u,0x7fffu,0x7fff};
    std::array<unsigned,3> levels{};
    bool loaded=false;
    double untilUpdate=0;
    unsigned random[6]{0xf22d0e56u,0x883126e9u,0xc624dd2fu,0x0702c49cu,0x9e353f7du,0x6fdf3b64u};
    State(){runtime.enabled=1;runtime.outputMode=2;runtime.services=this;runtime.levels=levels.data();runtime.fade.Reset();runtime.pitchTables={gainCurveStorage.tables.semitoneRatio,gainCurveStorage.tables.centRatio};}
    unsigned NextRandom(){
        const unsigned low=random[4],step=random[5],first=low+step;
        const unsigned carry=first<step||first<low,running=first+random[3]+carry,c2=running<random[3];
        random[4]=first;random[3]=running;
        const unsigned next=running+random[2]+c2,c3=next<random[2];random[2]=next;
        const unsigned last=next+random[1]+c3,c4=last<random[1];random[1]=last;random[0]+=last+c4;
        if(++random[5]==0&&++random[4]==0&&++random[3]==0&&++random[2]==0&&++random[1]==0)++random[0];
        return random[0];
    }
    NitrousVehicle& EligibleVehicle()override{return vehicle;}
    NitrousVehicle& Vehicle()override{return vehicle;}
    const unsigned* PackedParameters()override{return packed.data();}
    bool CinematicActive()override{return false;}
    bool VolumeGate()override{return true;}
    int SoundGate()override{return 1;}
    NitrousVoice* CreateVoice(NitrousVoiceKind kind,const int* parameters,unsigned count)override{
        auto&v=voices[kind==NitrousVoiceKind::Engine?1:0];v.graph.Restart();v.pcm.Stop();v.active=true;
        v.node={};v.node.inner=&v;std::copy_n(parameters,count,v.node.parameters);return &v.node;
    }
    void ReleaseVoice(NitrousVoice* node)override{auto&v=*static_cast<Voice*>(node->inner);v.active=false;v.pcm.Stop();node->inner=nullptr;}
    int ReadClaims(NitrousVoice& node)override{return static_cast<Voice*>(node.inner)->graph.Finished()?1:2;}
    void Publish(NitrousVoice&,unsigned)override{}
    void Tick(){
        UpdateNitrousVoiceParameters(runtime);
        runtime.fade.Advance(std::bit_cast<unsigned>(.02f));
        for(unsigned n=0;n<voices.size();++n){auto&v=voices[n];if(!v.active)continue;
            for(unsigned i=0;i<6;++i)if(v.pcm.PlayerFinished(i))v.graph.PlayerFinished(i);
            const auto players=v.graph.Update(std::span<const int>(v.node.parameters,n?8:9),20,[this]{return NextRandom();});
            unsigned i=0;std::string error;
            for(const auto&p:players){
                const float rate=std::clamp(p.parameters[0],0,65535)/4096.f;
                if(!p.active||rate==0){v.pcm.StopPlayer(i++);continue;}
                const auto pan=stereo.Levels(unsigned(p.parameters[3])&65535);
                const float level=float(std::clamp(p.parameters[2],0,32767)>>8)/127.f;
                if(!v.pcm.SetPlayer(i++,p.selector,rate,pan[0]*level,pan[1]*level,v.pcm.SampleLoops(p.selector),p.restart,error))throw std::runtime_error(error);
            }
        }
    }
};
NativeNitrousAudio::NativeNitrousAudio():state_(std::make_unique<State>()){}
NativeNitrousAudio::~NativeNitrousAudio()=default;
bool NativeNitrousAudio::Load(const std::filesystem::path& bank,std::string& error){
    auto s=std::make_unique<State>();
    for(unsigned i=0;i<2;++i){auto&v=s->voices[i];if(!v.graph.Load(bank,i!=0,error)||!v.pcm.LoadSamples(bank,v.graph.Samples(),error))return false;}
    s->loaded=true;state_=std::move(s);error.clear();return true;
}
void NativeNitrousAudio::Update(bool active,bool purge){auto&s=*state_;if(!s.loaded)return;s.vehicle.active=active;s.vehicle.engineRequested=purge;UpdateNitrousState(s.runtime);}
void NativeNitrousAudio::SetAzimuth(unsigned angle){
    auto& packed=state_->packed;
    packed[0]=(packed[0]&0xffff0000u)|(angle&0xffffu);
}
void NativeNitrousAudio::SetPitchCents(unsigned packedCents){
    auto& packed=state_->packed;
    packed[1]=(packed[1]&0xffffu)|((packedCents&0xffffu)<<16);
}
void NativeNitrousAudio::Render(std::span<short> output,unsigned rate,float gain){
    auto&s=*state_;if(!s.loaded||!rate)return;
    std::vector<short> mixed(output.size());
    for(std::size_t frame=0;frame<output.size()/2;){
        if(s.untilUpdate<=0){s.Tick();s.untilUpdate+=.02*rate;}
        const auto count=std::min(output.size()/2-frame,std::size_t(std::ceil(s.untilUpdate)));
        auto block=std::span<short>(mixed).subspan(frame*2,count*2);
        for(auto&v:s.voices)if(v.active)v.pcm.Render(block,rate);
        frame+=count;s.untilUpdate-=count;
    }
    for(std::size_t i=0;i<output.size();++i)output[i]=short(std::clamp(std::nearbyint(float(output[i])+mixed[i]*gain),-32768.f,32767.f));
}
}
