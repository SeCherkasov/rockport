#include "game/audio/speech/native_pursuit_sound_state.h"
#include "game/math/calculation.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/random.h"
#include "game/car/parts/native_car_part_resolver.h"

#include <algorithm>
#include <bit>
#include <utility>

namespace nfs::audio {
namespace {
float Seconds(std::uint32_t now,std::uint32_t since) {
    // 720D72: signed wrapped SUB, exact FILD, FMUL at active PC, FSTP DWORD.
    return math::WithPrecision([&]<class Real>() {
        return float(math::IntegerFloatProduct<Real>(std::bit_cast<std::int32_t>(now-since),.00025f));
    });
}
math::Calculation WideSeconds(std::uint32_t now,std::uint32_t since) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        return math::Calculation(math::IntegerFloatProduct<Real>(std::bit_cast<std::int32_t>(now-since),.00025f));
    });
}
}
bool NativePursuitSoundTuning::Read(const attrib::NativeAttributeImage& image,
        NativePursuitSoundTuning& out,std::string& error) {
    // Construct720489 resolves the default sound_ai collection, classBC683501.
    const auto* row=image.Find(0xbc683501u,0xeec2271au);
    if(!row || !image.Range(row->base,0xb1)) {error="missing SoundAI tuning layout";return false;}
    const auto base=row->base;
    const auto number=[&](unsigned offset){return std::bit_cast<float>(image.Word(base+offset));};
    const unsigned count=image.Word(base+0x10)>>16;
    const float first=count>0?number(0x18):0.f,second=count>1?number(0x1c):0.f;
    out.initialSpeechMinimum=number(0x74);out.lowSpeedMph=number(0x8c);out.speechDeadline=number(0x90);
    math::WithPrecision([&]<class Real>() {
        out.lostNear=float(Real(number(0x7c))+Real(first));
        out.lostFar=float(Real(number(0x7c))+Real(second));
    });
    error.clear();return true;
}
NativePursuitSoundState::NativePursuitSoundState(NativePursuitSoundTuning tuning):tuning_(tuning) {
    // Construct7206C0/72072D fills3..9 and swaps each position with bRandom(7).
    for(int role=3;role<10;++role)pendingRoles_.push_back(role);
    for(unsigned i=0;i<pendingRoles_.size();++i) {
        const unsigned pick=math::RandomBelow(unsigned(pendingRoles_.size()));
        if(pendingRoles_[i]!=pendingRoles_[pick])std::swap(pendingRoles_[i],pendingRoles_[pick]);
    }
}
int NativePursuitSoundState::RegisterGroundVoice(std::uintptr_t identity,std::string_view name,
        const frontend::native::NativeCarPartResolver& models,bool roadblock) {
    const unsigned model=models.ModelIndex(name);
    // PreparePursuitEnlistment71FA90:766130 must resolve a real CarTypeInfo;
    // model6B is the original missing-model sentinel.
    if(!identity || model==~0u || model==0x6bu)return -1;
    const int existing=GroundVoiceRole(identity);
    if(existing>0)return existing;
    // TakePendingOfKind70DB50: ordinary3..8; roadblock6..8. Hunted/heli9 and
    // reusable-voice distance reassignment are outside this ground-only owner.
    const auto found=std::find_if(pendingRoles_.begin(),pendingRoles_.end(),[&](int role){
        return roadblock?(role>=6 && role<=8):(role>=3 && role<=8);
    });
    if(found==pendingRoles_.end())return -1;
    const int role=*found;pendingRoles_.erase(found);voices_.push_back({identity,role});return role;
}
int NativePursuitSoundState::GroundVoiceRole(std::uintptr_t identity) const {
    for(const auto& voice:voices_)if(voice.identity==identity)return voice.role;
    return -1;
}
bool NativePursuitSoundState::IsSpottingCandidate(std::uintptr_t identity) const {
    // EAXCop+19C=700440; +1A0=707A70 answersfalse for ordinary ground EAXCop.
    const int role=GroundVoiceRole(identity);
    return role==2 || role==3 || role==4 || role==5 || role==9;
}
void NativePursuitSoundState::RemoveGroundVoice(std::uintptr_t identity) {
    const auto found=std::find_if(voices_.begin(),voices_.end(),[&](const auto& voice){return voice.identity==identity;});
    if(found==voices_.end())return;
    pendingRoles_.push_back(found->role);voices_.erase(found); // Remove7159D0.
    if(selectedVoice_==identity)selectedVoice_=0;
}
bool NativePursuitSoundState::AssignSpottingVoice(std::uintptr_t identity) {
    const auto current=std::find_if(voices_.begin(),voices_.end(),[&](const auto& voice){return voice.identity==identity;});
    if(current==voices_.end())return false;
    if(IsSpottingCandidate(identity)){
        if(!selectedVoice_)selectedVoice_=identity; // PublishSpottingSelection713310.
        return true;
    }
    // Assign713310: reuse the current voice, otherwise adopt a pursuing voice
    // of an eligible kind, swap an existing3/4/5/9 role, or draw3..5 and remove
    // that role from the pending pool. No individual cop increments158 here.
    if(selectedVoice_ && GroundVoiceRole(selectedVoice_)==current->role)return true;
    const auto other=std::find_if(voices_.begin(),voices_.end(),[](const auto& voice){
        return voice.role==3 || voice.role==4 || voice.role==5 || voice.role==9;
    });
    if(other!=voices_.end())std::swap(current->role,other->role);
    else {
        current->role=int(math::RandomBelow(3))+3;
        const auto pending=std::find(pendingRoles_.begin(),pendingRoles_.end(),current->role);
        if(pending!=pendingRoles_.end())pendingRoles_.erase(pending);
    }
    selectedVoice_=identity;return true;
}
void NativePursuitSoundState::ResetPursuit(std::uint32_t now) {
    while(!voices_.empty())RemoveGroundVoice(voices_.front().identity);
    // Reset71CB10 clears the current primary, but retains the lifetime158 count.
    primary_=0;phase_=2;mode_=1;nearby_=0;attachedAt_=now;lastActive_=lowSpeedAt_=0;elapsed_=0;
    lowSpeed_=false;initialChoice_=6;flow_=InitialFlow::Ready;flowCounter_=0;
    spottingRequest_=completionRequest_=returningSpotting_=false;
}
void NativePursuitSoundState::StepInitial(const NativePursuitSoundInput& input) {
    // 71E3F0 dispatch, initial Spotting choice6/1 and returning choice3 only.
    switch(flow_) {
    case InitialFlow::NoStep:return;
    case InitialFlow::Ready:
        if(phase_==0)flow_=InitialFlow::Selection; // 7046F0.
        return;
    case InitialFlow::Selection:
        if(phase_==2 || voices_.empty()) {
            flow_=InitialFlow::Ready;flowCounter_=0;initialChoice_=6;return;
        }
        if(!primary_ || elapsed_<tuning_.initialSpeechMinimum)return;
        if(input.nearestPursuerEventAge<10.f)initialChoice_=1;
        flow_=InitialFlow::Spotting;return; // 719B30.
    case InitialFlow::Spotting:
        if(phase_==2){flow_=InitialFlow::ModeTwoExit;return;}
        if(flowCounter_==0) {
            const NativePursuitSoundVehicle* chosen=nullptr;
            for(const auto& car:input.vehicles)
                if(car.active && car.ground && GroundVoiceRole(car.identity)>0 &&
                   (!chosen || car.distance<chosen->distance))chosen=&car;
            if(!chosen || !AssignSpottingVoice(chosen->identity)) {
                flow_=InitialFlow::Ready;return;
            }
            // BeginSpotting719.. emits E8 for choice3; normal initial spotting
            // calls PublishSpottingSelection. The audio consumer owns the line.
            spottingRequest_=true;
            if(initialChoice_!=3 && changes_>1)initialChoice_=3; // 719DD..
            ++flowCounter_;return;
        }
        // AdvanceCopSpeechDeadline71A.. is bypassed by choices1/5.
        if(initialChoice_!=1 && initialChoice_!=5 &&
           WideSeconds(currentTick_,lowSpeedAt_)>=tuning_.speechDeadline) {
            flowCounter_=0;flow_=InitialFlow::Retirement;return;
        }
        if(!input.copChannelFree && !input.spottingHeld) {
            flow_=InitialFlow::Completion;flowCounter_=0;
        }
        return;
    case InitialFlow::Retirement:
        if(phase_==2){flow_=InitialFlow::ModeTwoExit;return;}
        if(flowCounter_) {
            if(WideSeconds(currentTick_,lowSpeedAt_)>=tuning_.speechDeadline && input.selectedVoicePresent) {
                flow_=InitialFlow::Completion;flowCounter_=0;return;
            }
        } else if(input.retirementHeard &&
                  (WideSeconds(currentTick_,lowSpeedAt_)>1.f || input.playerSpeedMph<10.f) &&
                  input.selectedVoicePresent)++flowCounter_;
        if(!flowCounter_)flow_=InitialFlow::NoStep;
        return;
    case InitialFlow::ModeTwoExit:
        // 71A390 ends with virtual Reset700780, which restores Ready, not-1.
        flow_=InitialFlow::Ready;flowCounter_=0;initialChoice_=6;return;
    case InitialFlow::Completion:
        if(flowCounter_==0){completionRequest_=true;++flowCounter_;return;}
        if(input.speechQuiet){flow_=InitialFlow::NoStep;flowCounter_=0;}
        return;
    }
}
void NativePursuitSoundState::StepTask(std::uint32_t now,const NativePursuitSoundInput& input) {
    // RunSoundTask721560 does not synchronize actors while flag54.bit7 is set.
    if(input.speechSuppressed)return;
    currentTick_=now;
    // PickPair704E70 retains a valid existing player pursuit ahead of registry
    // alternatives. Only selecting a different playerIPursuit increments158.
    const NativePursuitSoundParticipant* participant=nullptr;
    for(const auto& candidate:input.participants)
        if(candidate.identity==primary_ && candidate.identity && candidate.playerPursuit){participant=&candidate;break;}
    if(!participant)for(const auto& candidate:input.participants)
        if(candidate.identity && candidate.playerPursuit){participant=&candidate;break;}
    if(participant) {
        if(primary_!=participant->identity) {
            ++changes_;
            if(!primary_)attachedAt_=now;
            primary_=participant->identity;
        }
    } else {primary_=0;attachedAt_=now;}

    // SynchronizeActors720E.. writes an unsigned-byte count into SoundAI148.
    // This is distinct from lifetime player-participant changes.
    std::uint8_t count=0;
    for(const auto& car:input.vehicles)
        if(car.active && car.ground && car.pursuing && car.hasPursuitAI &&
           (car.sightAge<.05f || (car.roadblockMember && car.heardBySpeech)))++count;
    const int previousPhase=phase_;
    if(!participant)phase_=2;
    else if(participant->ending || !participant->inSight || participant->state==2)phase_=1;
    else phase_=(nearby_ || input.helicopterVisible)?0:1;

    const auto lost=WideSeconds(now,lastActive_);
    if(phase_==0) {
        if(previousPhase!=0 && mode_==666 && lost<tuning_.lostFar) {
            mode_=1;flow_=InitialFlow::Spotting;flowCounter_=0;initialChoice_=3;returningSpotting_=true;
        }
        lastActive_=now;
    }
    // SynchronizePursuit720850, mode2 loss branch, then71F6E0 ->666.
    if(mode_==2 && (phase_==1 || phase_==2) && lost>tuning_.lostNear &&
       (!participant || (participant->state==2 && participant->level>0.f)))mode_=666;
    elapsed_=primary_ && (phase_==0 || phase_==1)?Seconds(now,attachedAt_):-1.f;

    // SyncPursuit consumes the previous actor count; SyncActors then publishes
    // the new148, followed by SyncPlayers and701090's flow operation.
    nearby_=count;
    if(input.playerSpeedMph<tuning_.lowSpeedMph && !lowSpeed_) {
        lowSpeedAt_=now;lowSpeed_=true;
    } else if(input.playerSpeedMph>=tuning_.lowSpeedMph) {
        lowSpeedAt_=now;lowSpeed_=false;
    }
    if(input.speechEnabled && !input.speechSuppressed && mode_==1) {
        StepInitial(input);
        // PursuitSpeechFlow slot8=700820 tests currentState==-1 exactly.
        if(flow_==InitialFlow::NoStep)mode_=2;
    }
}
bool NativePursuitSoundState::TakeSpottingRequest(){return std::exchange(spottingRequest_,false);}
bool NativePursuitSoundState::TakeCompletionRequest(){return std::exchange(completionRequest_,false);}
} // namespace nfs::audio
