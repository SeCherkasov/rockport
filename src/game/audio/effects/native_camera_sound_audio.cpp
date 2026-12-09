#include "game/audio/effects/native_camera_sound_audio.h"
#include "game/audio/effects/native_camera_sound_graph.h"
#include "game/audio/vehicle/native_aems_player_level.h"
#include "game/audio/vehicle/native_siren_playback.h"
#include "game/audio/vehicle/native_siren_stereo.h"
#include "game/audio/output/native_pcm_output.h"
#include "platform/game_directory.h"
#include "platform/fp_environment.h"
#include "core/log.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <fstream>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <thread>
namespace nfs::audio {
struct NativeCameraSoundAudio::State {
    NativeCameraSoundGraph graph;
    NativeSirenPlayback pcm;
    NativeSirenStereo stereo;
    NativePcmOutput output;
    std::mutex mutex;
    std::condition_variable wake;
    std::thread worker;
    std::string failure;
    double untilUpdate=0;
    int level=0,requestLevel=0;
    unsigned sequence=0,peak=0;
    std::uint64_t submittedFrames=0;
    bool audibleLogged=false,completeLogged=true;
    bool ready=false,active=false,stopping=false;
    ~State(){Stop();}
    void Stop() {
        {std::lock_guard lock(mutex);stopping=true;}
        wake.notify_one();
        if(worker.joinable())worker.join();
        output.Close();
        Complete(true);
        for(unsigned i=0;i<3;++i)pcm.StopPlayer(i);
        active=false;failure.clear();stopping=false;untilUpdate=0;
    }
    void Complete(bool released) {
        if(completeLogged)return;
        LogInfo("Native PhotoFinish Common2 complete: id=%u requestLevel=%d level=%d submittedFrames=%llu peak=%u released=%u",
            sequence,requestLevel,level,static_cast<unsigned long long>(submittedFrames),peak,unsigned(released));
        completeLogged=true;
    }
    void Step() {
        for(unsigned i=0;i<3;++i)if(pcm.PlayerFinished(i))graph.PlayerFinished(i);
        const std::array<int,8> input{0,level,0,0,0,0,0,0};
        const auto players=graph.Update(input,20);
        for(unsigned i=0;i<players.size();++i) {
            const auto& player=players[i];
            if(!player.active){pcm.StopPlayer(i);continue;}
            const auto pan=stereo.Levels(unsigned(player.parameters[3])&65535u);
            const float gain=NativeAemsPlayerLevel(player.parameters[2],player.parameters[8]);
            const float rate=std::clamp(player.parameters[0],0,65535)/4096.f;
            if(!pcm.SetPlayer(i,player.selector,rate,pan[0]*gain,pan[1]*gain,
                             pcm.SampleLoops(player.selector),player.restart,failure))
                throw std::runtime_error(failure);
        }
        if(graph.Finished())active=false;
    }
    void Render(std::span<short> samples,unsigned rate) {
        std::fill(samples.begin(),samples.end(),0);
        if(!active||!rate)return;
        struct Restore {platform::NativeFpMode previous=platform::NativeFpMode::Capture();~Restore(){previous.Apply();}} restore;
        platform::NativeFpMode::ApplyDeviceMode();
        for(std::size_t frame=0;frame<samples.size()/2&&active;) {
            if(untilUpdate<=0){Step();untilUpdate+=.02*rate;}
            if(!active)break;
            const auto count=std::min(samples.size()/2-frame,std::size_t(std::ceil(untilUpdate)));
            pcm.Render(samples.subspan(frame*2,count*2),rate);
            frame+=count;untilUpdate-=count;
        }
    }
    bool Fill() {
        try {
            while(output.Queued()<882&&active) {
                std::vector<short> samples(441*2);
                Render(samples,44100);
                unsigned blockPeak=0;
                for(short value:samples)blockPeak=std::max(blockPeak,unsigned(std::abs(int(value))));
                const auto frames=samples.size()/2;
                if(!output.Submit(std::move(samples)))throw std::runtime_error("cannot queue camera sound");
                submittedFrames+=frames;peak=std::max(peak,blockPeak);
                if(blockPeak&&!audibleLogged) {
                    LogInfo("Native PhotoFinish Common2 PCM: id=%u requestLevel=%d level=%d submittedFrames=%llu blockFrames=%zu peak=%u",
                        sequence,requestLevel,level,static_cast<unsigned long long>(submittedFrames),frames,blockPeak);
                    audibleLogged=true;
                }
                if(!active)Complete(false);
            }
            return true;
        } catch(const std::exception& e){failure=e.what();return false;}
    }
    void Run() {
        std::unique_lock lock(mutex);
        while(!stopping) {
            wake.wait(lock,[&]{return stopping||active;});
            if(stopping||!Fill())return;
            wake.wait_for(lock,std::chrono::milliseconds(4),[&]{return stopping;});
        }
    }
};
NativeCameraSoundAudio::NativeCameraSoundAudio():state_(std::make_unique<State>()){}
NativeCameraSoundAudio::~NativeCameraSoundAudio()=default;
bool NativeCameraSoundAudio::Load(const std::filesystem::path& root,std::string& error) {
    std::ifstream manifest(platform::BundledAssetPath("manifests/player-sound.txt"));
    if(!manifest){error="cannot open player sound manifest";return false;}
    std::filesystem::path bank;std::string line;
    while(std::getline(manifest,line)) {
        std::istringstream row(line);std::string key,path;
        if(!(row>>key>>path)||key.starts_with('#')||key!="camera-bank")continue;
        if(!bank.empty()){error="duplicate camera sound bank";return false;}
        bank=root/path;
    }
    if(bank.empty()){error="missing camera sound bank";return false;}
    auto next=std::make_unique<State>();
    if(!next->graph.Load(bank,error)||!next->pcm.LoadSamples(bank,next->graph.Samples(),error))return false;
    next->ready=true;state_=std::move(next);error.clear();return true;
}
void NativeCameraSoundAudio::Request(int level) {
    auto& s=*state_;std::lock_guard lock(s.mutex);
    if(!s.ready||s.active)return;
    for(unsigned i=0;i<3;++i)s.pcm.StopPlayer(i);
    s.graph.Restart();s.level=s.requestLevel=std::clamp(level,0,32767);s.untilUpdate=0;s.active=true;
    ++s.sequence;s.peak=0;s.submittedFrames=0;s.audibleLogged=false;s.completeLogged=false;
    s.wake.notify_one();
}
bool NativeCameraSoundAudio::Pump(int level,std::string& error) {
    auto& s=*state_;std::lock_guard lock(s.mutex);s.level=std::clamp(level,0,32767);
    if(!s.failure.empty()){error=s.failure;return false;}
    if(!s.active||s.worker.joinable())return true;
    if(!s.output.Open(error))return false;
    try{s.worker=std::thread(&State::Run,&s);}
    catch(const std::system_error& e){s.output.Close();error=std::string("cannot start camera sound thread: ")+e.what();return false;}
    return true;
}
void NativeCameraSoundAudio::Release(){auto& s=*state_;std::lock_guard lock(s.mutex);if(s.active)s.graph.RequestRelease();}
void NativeCameraSoundAudio::Stop(){state_->Stop();}
bool NativeCameraSoundAudio::Active()const{auto& s=*state_;std::lock_guard lock(s.mutex);return s.active;}
void NativeCameraSoundAudio::Render(std::span<short> samples,unsigned rate){auto& s=*state_;std::lock_guard lock(s.mutex);s.Render(samples,rate);}
}
