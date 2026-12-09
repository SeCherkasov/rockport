#include "game/audio/effects/native_frontend_sound.h"
#include "game/audio/banks/native_abk_bank.h"
#include "game/audio/output/native_pcm_output.h"
#include "game/audio/curves/gain_curve.h"
#include "platform/game_directory.h"
#include "game/frontend/messages/indexed_message.h"
#include <sstream>
#include <algorithm>
#include <cmath>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <system_error>
#include <cstring>
#include <fstream>
#include <vector>
namespace nfs::audio {
namespace {
using Bytes=std::span<const std::uint8_t>;
unsigned Word(Bytes b,std::size_t p){return unsigned(b[p])|unsigned(b[p+1])<<8|unsigned(b[p+2])<<16|unsigned(b[p+3])<<24;}
// ABKC pointer fixups name the data tables independently of their location.
// A CommonSample selector is count + {tag 0000FF00, sample, zero} rows.
// Read its authored mapping rather than treating an event as a sample index.
bool ReadSelector(const std::filesystem::path& path,unsigned count,std::vector<unsigned>& out,std::string& error){
    std::ifstream file(path,std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(file),{}};
    const Bytes b=bytes;
    const auto range=[&](std::size_t p,std::size_t size){return p<=b.size()&&size<=b.size()-p;};
    if(!range(0,0x5c)||std::memcmp(b.data(),"ABKC",4)!=0){error="invalid UI module";return false;}
    const auto bank=Word(b,0x20);
    if(!range(bank,0x14)||std::memcmp(b.data()+bank,"BNKl",4)!=0){error="invalid UI sample table";return false;}
    const unsigned samples=unsigned(b[bank+6])|unsigned(b[bank+7])<<8;
    const auto table=Word(b,0x34);
    if(!range(table,4)||Word(b,table)>(b.size()-table-4)/4){error="invalid UI relocations";return false;}
    std::size_t selected=~std::size_t(0);
    for(unsigned i=0;i<Word(b,table);++i){
        const auto pointer=Word(b,table+4+i*4);
        if(!range(pointer,4))continue;
        const auto at=Word(b,pointer);
        if(!range(at,4)||Word(b,at)!=count||!range(at+4,count*12))continue;
        bool valid=true;
        for(unsigned row=0;row<count;++row){const auto p=at+4+row*12;
            if(Word(b,p)!=0xff00||Word(b,p+4)>=samples||Word(b,p+8)!=0){valid=false;break;}}
        if(!valid)continue;
        if(selected!=~std::size_t(0)&&selected!=at){error="ambiguous UI selector";return false;}
        selected=at;
    }
    if(selected==~std::size_t(0)){error="unsupported UI selector";return false;}
    for(unsigned i=0;i<count;++i)out.push_back(Word(b,selected+8+i*12));
    return true;
}

}
struct NativeFrontendSound::State {
    NativeAbkBank bank,frontendBank;
    std::vector<unsigned> selector,frontendSelector;
    struct Voice {unsigned sample;double position=0;bool frontend=false;};
    std::vector<Voice> voices;
    NativePcmOutput output;
    std::mutex mutex;
    std::condition_variable wake;
    std::thread worker;
    std::string failure;
    float gain=1;
    bool stopping=false;

    ~State(){Stop();}
    bool Fill();
    void Run(){
        std::unique_lock lock(mutex);
        while(!stopping){
            wake.wait(lock,[&]{return stopping || !voices.empty();});
            if(stopping || !Fill())return;
            wake.wait_for(lock,std::chrono::milliseconds(4),[&]{return stopping;});
        }
    }
    void Stop(){
        {
            std::lock_guard lock(mutex);
            stopping=true;
        }
        wake.notify_one();
        if(worker.joinable())worker.join();
        voices.clear();
        output.Close();
        failure.clear();
        stopping=false;
    }
    void Add(Voice voice){
        std::lock_guard lock(mutex);
        voices.push_back(voice);
        wake.notify_one();
    }
};
NativeFrontendSound::NativeFrontendSound():state_(std::make_unique<State>()){}
NativeFrontendSound::~NativeFrontendSound()=default;
bool NativeFrontendSound::Load(const std::filesystem::path& root,std::string& error){
    auto next=std::make_unique<State>();
    std::ifstream manifest(platform::BundledAssetPath("manifests/frontend-sounds.txt"));
    if(!manifest){error="cannot open frontend sound bindings";return false;}
    std::string line,common,frontend;
    while(std::getline(manifest,line)){
        std::istringstream row(line);std::string kind,path;
        if(!(row>>kind>>path)||kind.starts_with('#'))continue;
        if(kind=="common-bank")common=path;
        else if(kind=="frontend-bank")frontend=path;
    }
    if(common.empty()||frontend.empty()){error="incomplete frontend sound bindings";return false;}
    if(!ReadSelector(root/common,0x17,next->selector,error)||
       !ReadSelector(root/frontend,0xa0-0x17,next->frontendSelector,error)||
       !next->bank.Load(root/common,error,next->selector)||
       !next->frontendBank.Load(root/frontend,error,next->frontendSelector))return false;
    state_=std::move(next);return true;
}
void NativeFrontendSound::Message(std::uint32_t message){
    const int code=frontend::ResolveIndexedMessage(message);
    if(code<0)return;
    if(code<0x17){Play(unsigned(code));return;}
    // FrontEndSound::Play (4B9470) keeps these voices persistent. Their
    // lifecycle belongs to the separate car/effect owner, not UI one-shots.
    if(code>=0x67&&code<=0x76&&code!=0x6e&&code!=0x6f)return;
    PlayFrontend(unsigned(code-0x17));
}
void NativeFrontendSound::PlayFrontend(unsigned code){
    auto& s=*state_;if(code>=s.frontendSelector.size())return;
    const unsigned index=s.frontendSelector[code];
    if(s.frontendBank.Samples()[index].pcm.empty())return;
    s.Add({index,0,true});
}
void NativeFrontendSound::Play(unsigned code){
    auto& s=*state_;if(code>=s.selector.size())return;
    const unsigned index=s.selector[code];
    if(s.bank.Samples()[index].pcm.empty())return;
    s.Add({index});
}
bool NativeFrontendSound::Pump(float gain,std::string& error){
    auto& s=*state_;
    std::lock_guard lock(s.mutex);
    s.gain=std::isfinite(gain)?std::clamp(gain,0.f,1.f):0;
    if(!s.failure.empty()){error=s.failure;return false;}
    if(s.voices.empty() || s.worker.joinable())return true;
    if(!s.output.Open(error))return false;
    try {
        s.worker=std::thread(&State::Run,&s);
    } catch(const std::system_error& ex) {
        s.output.Close();
        error=std::string("cannot start frontend audio thread: ")+ex.what();
        return false;
    }
    return true;
}
bool NativeFrontendSound::State::Fill(){
    // Output levels measured against the decoded banks on the i686 frontend,
    // with the same profile sliders and the capture device at unity.
    constexpr float commonOutputGain=0.17f, frontendOutputGain=0.11f;
    // At most 20 ms of queued effects: new clicks can overlap active voices
    // without waiting behind an earlier sound or the licensed music stream.
    while(output.Queued()<882&&!voices.empty()){
        std::vector<short> pcm(441*2);
        for(unsigned frame=0;frame<441;++frame){
            float mixed[2]{};
            for(auto& voice:voices){
                const auto& sample=(voice.frontend?frontendBank:bank).Samples()[voice.sample];
                const auto count=sample.pcm.size()/sample.channels;
                const auto index=std::size_t(voice.position);
                if(index>=count)continue;
                for(unsigned channel=0;channel<2;++channel){
                    const auto at=index*sample.channels+(sample.channels==1?0:channel);
                    const float a=sample.pcm[at];
                    const float b=index+1<count?sample.pcm[at+sample.channels]:0;
                    const float sampleValue=a+(b-a)*float(voice.position-double(index));
                    mixed[channel]+=sampleValue*(voice.frontend?frontendOutputGain:commonOutputGain);
                }
                voice.position+=double(sample.rate)/44100;
            }
            for(unsigned channel=0;channel<2;++channel)
                pcm[frame*2+channel]=short(std::clamp(std::nearbyint(mixed[channel]*gain),-32768.f,32767.f));
        }
        std::erase_if(voices,[&](const auto& voice){
            const auto& sample=(voice.frontend?frontendBank:bank).Samples()[voice.sample];
            return voice.position>=sample.pcm.size()/sample.channels;
        });
        if(!output.Submit(std::move(pcm))){failure="cannot queue frontend effects";return false;}
    }
    return true;
}
void NativeFrontendSound::Stop(){state_->Stop();}
float NativeFrontendChannelGain(float master,float channel){
    master=std::clamp(master,0.f,1.f);
    channel=std::clamp(channel,0.f,1.f);
    const int input=int(master*32767.f);
    const float curve=float(SampleGainCurve(1,input,0))*0.00003051851f;
    return std::clamp(master*channel*curve,0.f,1.f);
}
}
