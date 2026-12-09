#include "native_siren_playback_adapter.h"
#include "native_siren_graph.h"
#include "native_siren_playback.h"
#include "native_siren_stereo.h"
#include "platform/fp_environment.h"
#include <algorithm>
#include <cmath>
#include <mutex>
#include <vector>
namespace nfs::audio {
struct NativeSirenPlaybackAdapter::State {
    struct Voice {
        VehicleEffectVoice node{};
        std::array<int,9> parameters{};
        NativeSirenGraph graph;
        NativeSirenPlayback playback;
        bool ready=false;
    };
    std::filesystem::path bank;
    Random random;NativeSirenStereo stereo;
    float updateMilliseconds=0;
    double untilUpdate=0;
    std::vector<std::unique_ptr<Voice>> voices;
    mutable std::mutex mutex;
    std::string failure;
    CarPositionQuery carPosition,rearPosition;
    GameRandomStateQuery gameRandomState;
    GameRandomQuery gameRandom;
    Voice* Find(VehicleEffectVoice* node){
        for(auto& voice:voices)if(&voice->node==node)return voice.get();
        return nullptr;
    }
    void Update(){
        // The original audio device establishes PC24 independently of the
        // simulation thread. Restore the submitter's controls after the tick.
        const auto previous=platform::NativeFpMode::Capture();
        platform::NativeFpMode::ApplyDeviceMode();
        try {
            for(auto& voice:voices)if(voice->ready){
                const auto players=voice->graph.Update(voice->parameters,updateMilliseconds,random);
                unsigned index=0;
                for(const auto& player:players){
                    if(!player.active){voice->playback.StopPlayer(index++);continue;}
                    const auto channels=stereo.Levels(unsigned(player.parameters[3])&65535);
                    const float level=std::clamp(player.parameters[2],0,32767)/32767.f;
                    const float rate=std::clamp(player.parameters[0],0,65535)/4096.f;
                    if(rate==0){voice->playback.StopPlayer(index++);continue;}
                    if(!voice->playback.SetPlayer(index++,player.selector,rate,
                            channels[0]*level,channels[1]*level,true,player.restart,failure))
                        throw std::runtime_error(failure);
                }
            }
        }catch(...){previous.Apply();throw;}
        previous.Apply();
    }
};
NativeSirenPlaybackAdapter::NativeSirenPlaybackAdapter(std::filesystem::path bank,
        Random random,float milliseconds):state_(std::make_unique<State>()){
    state_->bank=std::move(bank);state_->random=std::move(random);
    state_->updateMilliseconds=milliseconds;
}
NativeSirenPlaybackAdapter::~NativeSirenPlaybackAdapter()=default;
void NativeSirenPlaybackAdapter::SetCarPositionQuery(CarPositionQuery query){
    std::lock_guard lock(state_->mutex);state_->carPosition=std::move(query);
}
std::optional<std::array<unsigned,16>> NativeSirenPlaybackAdapter::CarPosition(const car::DrivingState& car)const{
    // The owner's destructor clears this binding under the same lock before
    // releasing its listener/geometry fields.
    std::lock_guard lock(state_->mutex);
    if(!state_->carPosition)return std::nullopt;
    struct RestoreMode {
        platform::NativeFpMode previous=platform::NativeFpMode::Capture();
        ~RestoreMode(){previous.Apply();}
    } restore;
    platform::NativeFpMode::ApplyDeviceMode();
    return state_->carPosition(car);
}
void NativeSirenPlaybackAdapter::SetRearPositionQuery(CarPositionQuery query) {
    std::lock_guard lock(state_->mutex);state_->rearPosition=std::move(query);
}
std::optional<std::array<unsigned,16>> NativeSirenPlaybackAdapter::RearPosition(const car::DrivingState& car)const {
    std::lock_guard lock(state_->mutex);
    if(!state_->rearPosition)return {};
    struct Restore {platform::NativeFpMode previous=platform::NativeFpMode::Capture();~Restore(){previous.Apply();}} restore;
    platform::NativeFpMode::ApplyDeviceMode();
    return state_->rearPosition(car);
}
void NativeSirenPlaybackAdapter::SetGameRandomStateQuery(GameRandomStateQuery query) {
    std::lock_guard lock(state_->mutex);state_->gameRandomState=std::move(query);
}
bool NativeSirenPlaybackAdapter::WithGameRandomState(const std::function<void(unsigned*,float)>& action)const {
    std::lock_guard lock(state_->mutex);
    if(!state_->gameRandomState)return false;
    struct Restore {platform::NativeFpMode previous=platform::NativeFpMode::Capture();~Restore(){previous.Apply();}} restore;
    platform::NativeFpMode::ApplyDeviceMode();
    state_->gameRandomState(action);return true;
}
std::optional<unsigned> NativeSirenPlaybackAdapter::AudioRandom()const {
    std::lock_guard lock(state_->mutex);
    if(!state_->carPosition||!state_->random)return {};
    return state_->random();
}
void NativeSirenPlaybackAdapter::SetGameRandomQuery(GameRandomQuery query) {
    std::lock_guard lock(state_->mutex);state_->gameRandom=std::move(query);
}
std::optional<unsigned> NativeSirenPlaybackAdapter::GameRandomBelow(unsigned range)const {
    std::lock_guard lock(state_->mutex);
    if(!state_->gameRandom)return {};
    return state_->gameRandom(range);
}
void NativeSirenPlaybackAdapter::Name(SignalVoiceKind,void*){}
VehicleEffectVoice* NativeSirenPlaybackAdapter::Allocate(SignalVoiceKind kind){
    if(kind!=SignalVoiceKind::Siren)return nullptr;
    std::lock_guard lock(state_->mutex);
    auto voice=std::make_unique<State::Voice>();auto* node=&voice->node;
    state_->voices.push_back(std::move(voice));return node;
}
int NativeSirenPlaybackAdapter::Build(SignalVoiceKind kind,VehicleEffectVoice& node){
    std::lock_guard lock(state_->mutex);auto& s=*state_;
    auto* voice=s.Find(&node);
    if(kind!=SignalVoiceKind::Siren||!voice||!s.random||
       !std::isfinite(s.updateMilliseconds)||s.updateMilliseconds<=0){
        s.failure="missing native siren playback bindings";return -1;
    }
    if(!voice->graph.Load(s.bank,s.failure)||!voice->playback.Load(s.bank,s.failure))return -1;
    voice->ready=true;node.inner=voice;return 0;
}
void NativeSirenPlaybackAdapter::Fallback(SignalVoiceKind){}
void NativeSirenPlaybackAdapter::Release(SignalVoiceKind,VehicleEffectVoice* node){
    std::lock_guard lock(state_->mutex);
    std::erase_if(state_->voices,[&](const auto& voice){return &voice->node==node;});
}
void NativeSirenPlaybackAdapter::Abandon(SignalVoiceKind kind,VehicleEffectVoice* node){Release(kind,node);}
void NativeSirenPlaybackAdapter::Submit(SignalVoiceKind kind,VehicleEffectVoice& node){
    if(kind!=SignalVoiceKind::Siren)return;
    std::lock_guard lock(state_->mutex);
    if(auto* voice=state_->Find(&node))std::copy_n(node.parameters,9,voice->parameters.begin());
}
std::string NativeSirenPlaybackAdapter::Failure()const{
    std::lock_guard lock(state_->mutex);return state_->failure;
}
void NativeSirenPlaybackAdapter::Render(std::span<std::int16_t> stereo,unsigned rate,float gain){
    if(!rate||!std::isfinite(gain))return;
    std::lock_guard lock(state_->mutex);auto& s=*state_;
    try {
        for(std::size_t frame=0;frame<stereo.size()/2;){
            if(s.untilUpdate<=0){s.Update();s.untilUpdate+=double(s.updateMilliseconds)*rate/1000;}
            const auto count=std::min(stereo.size()/2-frame,std::size_t(std::ceil(s.untilUpdate)));
            std::vector<std::int16_t> mixed(count*2,0);
            for(auto& voice:s.voices)if(voice->ready)voice->playback.Render(mixed,rate);
            for(std::size_t i=0;i<mixed.size();++i)
                stereo[frame*2+i]=std::int16_t(std::clamp(std::nearbyint(stereo[frame*2+i]+mixed[i]*gain),-32768.f,32767.f));
            frame+=count;s.untilUpdate-=count;
        }
    }catch(const std::exception& error){s.failure=error.what();}
}
}
