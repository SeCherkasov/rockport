#include "game/audio/voices/native_stitch_playback.h"
#include "game/audio/voices/native_stitch_bank.h"
#include "game/audio/voices/native_collision_stitch_graph.h"
#include "game/audio/vehicle/native_siren_playback.h"
#include "game/audio/vehicle/native_siren_stereo.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "platform/fp_environment.h"
#include <algorithm>
#include <bit>
#include <stdexcept>
namespace nfs::audio {
namespace {
int Q15(unsigned a,unsigned b){return std::bit_cast<int>(a*b)>>15;}
int Pan(unsigned authored,unsigned offset){return std::bit_cast<int>(authored+offset+65536u)%65536;}
int Clamp(int value,int upper){return std::clamp(value,0,upper);}
}
struct NativeStitchPlayback::State {
    struct Voice;
    struct Sample {
        Voice* owner=nullptr;
        const NativeStitchBank::Sample* descriptor=nullptr;
        NativeCollisionStitchGraph graph;
        unsigned channel=0;
        int volume=0,pitch=0;
        std::array<unsigned,6> settings{};
        bool queued=true,live=false,retiring=false,dead=false,first=true;
    };
    struct Voice final:StitchEffectVoice {
        const NativeStitchBank::Stitch* descriptor=nullptr;
        std::array<unsigned,6> settings{0,32767,4096,0,0,0};
        std::vector<Sample*> samples;
    };
    NativeStitchBank bank;
    NativeCollisionStitchGraph prototype;
    NativeSirenPlayback pcm;
    NativeSirenStereo stereo;
    RandomBelow random;
    std::vector<std::unique_ptr<Voice>> voices;
    std::vector<std::unique_ptr<Sample>> samples;
    std::vector<Sample*> pending,live,retiring;
    std::vector<unsigned> freeChannels;
    unsigned nextChannel=0;
    bool paused=false,enabled=true;
    unsigned Channel(){if(freeChannels.empty())return nextChannel++;const unsigned out=freeChannels.back();freeChannels.pop_back();return out;}
    Voice& Find(StitchEffectVoice& voice){
        const auto found=std::find_if(voices.begin(),voices.end(),[&](const auto& item){return item.get()==&voice;});
        if(found==voices.end())throw std::runtime_error("cSTICH voice belongs to another queue");
        return **found;
    }
    void Drop(Sample& sample){
        std::erase(pending,&sample);std::erase(live,&sample);sample.queued=false;
        if(sample.live&&!sample.retiring){
            // GuardedRelease831782 notifies the independent module's +0C
            // watcher. The module remains alive until its graph destroys it.
            if(sample.owner)sample.settings=sample.owner->settings;
            sample.retiring=true;sample.graph.RequestRelease();retiring.push_back(&sample);
        }else if(!sample.live)sample.dead=true;
    }
    void Collect(){
        for(const auto& sample:samples)if(sample->dead){
            pcm.StopPlayer(sample->channel);freeChannels.push_back(sample->channel);
            if(sample->owner)std::erase(sample->owner->samples,sample.get());
            std::erase(pending,sample.get());std::erase(live,sample.get());std::erase(retiring,sample.get());
        }
        std::erase_if(samples,[](const auto& sample){return sample->dead;});
    }
    void Trim(){
        if(pending.size()+live.size()<=25)return;
        std::size_t excess=pending.size()+live.size()-25;
        for(unsigned rank=0;rank<=10&&excess;++rank){
            // Playback.Prune4CEB80 visits pending pairs before Sample.Prune
            // visits the active registry. Both preserve their insertion order.
            for(auto* list:{&pending,&live}){
                auto copy=*list;
                for(auto* sample:copy){
                    if(!excess)break;
                    if(sample->descriptor->rank<=rank){Drop(*sample);--excess;}
                }
            }
        }
    }
    void Start(Sample& sample){
        const auto& descriptor=*sample.descriptor;
        sample.volume=int(descriptor.volume)-int(descriptor.volumeSpread?random(descriptor.volumeSpread):0);
        const int spread=descriptor.pitchSpread;
        sample.pitch=int(descriptor.pitch)-int(spread?random(unsigned(spread<0?-spread:spread)):0);
        sample.queued=false;sample.live=true;live.push_back(&sample);
    }
    void Advance(){
        if(paused)return;
        // StitchPlayback.Update4CAB00 removes the last pending pair first.
        while(!pending.empty()){
            auto* sample=pending.back();pending.pop_back();Start(*sample);
        }
        auto active=live;active.insert(active.end(),retiring.begin(),retiring.end());
        for(auto* sample:active){
            if(!sample->live)continue;
            if(pcm.PlayerFinished(sample->channel))sample->graph.PlayerFinished();
            const auto& d=*sample->descriptor;
            const auto& settings=sample->retiring?sample->settings:sample->owner->settings;
            int pitch=sample->pitch;
            if(sample->first){
                pitch=math::WithPrecision([&]<class Real>{
                    const int headroom=std::bit_cast<int>(4096u-settings[2]);
                    const auto factor=math::IntegerFloatProduct<Real>(headroom,.00024414062f);
                    return math::IntegerConversion::ToInt32(math::IntegerCalculationProduct<Real>(pitch,factor));
                });
                sample->first=false;
            }
            const std::array<int,10> input{Clamp(d.kind,16),Clamp(d.sample,1023),
                Clamp(Q15(unsigned(sample->volume),settings[1]),32767),Clamp(pitch,8192),
                Clamp(Pan(d.pan,settings[3]),65536),Clamp(d.delay,4000),32767,
                Clamp(std::bit_cast<int>(settings[5]),32767),25000,0};
            const auto& player=sample->graph.Update(input,20,[&](const NativeSirenGraph::Player& player){
                const float rate=Clamp(player.parameters[0],65535)/4096.f;
                if(!player.active){pcm.StopPlayer(sample->channel);return std::array<int,2>{};}
                const auto pan=stereo.Levels(unsigned(player.parameters[3])&65535u);
                const float level=float(Clamp(player.parameters[2],32767)>>8)/127.f;
                std::string error;
                if(!pcm.SetPlayer(sample->channel,player.selector,rate,pan[0]*level,pan[1]*level,
                                  pcm.SampleLoops(player.selector),player.restart,error))throw std::runtime_error(error);
                return pcm.PlayerPosition(sample->channel);
            });
            (void)player;
            if(sample->graph.Finished())sample->dead=true;
        }
        Collect();
        for(auto& voice:voices)voice->active=std::any_of(voice->samples.begin(),voice->samples.end(),
            [](const auto* sample){return !sample->retiring&&(sample->queued||sample->live);});
    }
};
NativeStitchPlayback::NativeStitchPlayback():state_(std::make_unique<State>()){}
NativeStitchPlayback::~NativeStitchPlayback()=default;
bool NativeStitchPlayback::Load(const std::filesystem::path& package,const std::filesystem::path& bank,
                               RandomBelow random,std::string& error){
    if(!random){error="cSTICH has no game random source";return false;}
    auto next=std::make_unique<State>();next->random=std::move(random);
    if(!next->bank.Load(package,error)||!next->prototype.Load(bank,error)||
       !next->pcm.LoadSamples(bank,next->prototype.Samples(),error))return false;
    state_=std::move(next);error.clear();return true;
}
void* NativeStitchPlayback::Fetch(unsigned group,unsigned index){
    if(group!=0)throw std::runtime_error("unsupported cSTICH AEMS category");
    return const_cast<NativeStitchBank::Stitch*>(&state_->bank.Get(group,index));
}
StitchEffectVoice* NativeStitchPlayback::Create(void* stitch){
    const auto category=state_->bank.Category(0);
    const auto found=std::find_if(category.begin(),category.end(),[&](const auto& item){return &item==stitch;});
    if(found==category.end())throw std::runtime_error("cSTICH descriptor belongs to another bank");
    auto voice=std::make_unique<State::Voice>();voice->descriptor=&*found;
    auto* out=voice.get();state_->voices.push_back(std::move(voice));return out;
}
void NativeStitchPlayback::Play(StitchEffectVoice& node,const unsigned (&parameters)[6]){
    auto& s=*state_;auto& voice=s.Find(node);
    if(!voice.samples.empty())throw std::runtime_error("cSTICH voice has already played");
    std::copy_n(parameters,6,voice.settings.begin());
    voice.settings[1]=unsigned(Q15(voice.settings[1],32767));
    for(const auto& descriptor:voice.descriptor->samples){
        if(descriptor.kind!=0)throw std::runtime_error("unsupported cSTICH sample module");
        auto sample=std::make_unique<State::Sample>();sample->descriptor=&descriptor;sample->owner=&voice;
        sample->graph=s.prototype;sample->graph.Restart();sample->channel=s.Channel();
        s.pending.push_back(sample.get());voice.samples.push_back(sample.get());s.samples.push_back(std::move(sample));
    }
    voice.active=!voice.samples.empty();s.Trim();
}
void NativeStitchPlayback::Publish(StitchEffectVoice& node,const unsigned (&parameters)[6]){
    std::copy_n(parameters,6,state_->Find(node).settings.begin());
}
void NativeStitchPlayback::Release(StitchEffectVoice* node){
    if(!node)return;
    auto& s=*state_;auto& voice=s.Find(*node);
    for(auto* sample:voice.samples){s.Drop(*sample);sample->owner=nullptr;}
    s.Collect();
    std::erase_if(s.voices,[&](const auto& item){return item.get()==node;});
}
void NativeStitchPlayback::Advance(){
    const auto previous=platform::NativeFpMode::Capture();platform::NativeFpMode::ApplyDeviceMode();
    try{state_->Advance();previous.Apply();}catch(...){previous.Apply();throw;}
}
void NativeStitchPlayback::Render(std::span<std::int16_t> out,unsigned rate){if(!state_->paused)state_->pcm.Render(out,rate);}
void NativeStitchPlayback::SetPaused(bool value){state_->paused=value;}
void NativeStitchPlayback::SetVolumeEnabled(bool value){state_->enabled=value;}
bool NativeStitchPlayback::Paused(){return state_->paused;}
bool NativeStitchPlayback::VolumeEnabled(){return state_->enabled;}
}
