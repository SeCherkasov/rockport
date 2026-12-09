#include "game/frontend/widgets/native_race_countdown.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/math/precision_arithmetic.h"
#include <bit>
#include <limits>
#include <utility>

namespace nfs::frontend::native {
bool NativeRaceCountdown::BindPackage(NativePackage& package,std::string& error) {
    // Countdown::ResolveArt_59DD30.
    group_=package.FindHash(NativePackageRegistry::NameHash("321_GO_GROUP"));
    digit_=package.FindHash(NativePackageRegistry::NameHash("321_GO"));
    shadow_=package.FindHash(NativePackageRegistry::NameHash("321_GO_SHADOW"));
    if(!group_||!digit_||!shadow_) {error="race HUD is missing its countdown art";return false;}
    step_=-1;startTick_=currentTick_=0;started_=false;cues_.clear();Publish();return true;
}
void NativeRaceCountdown::Start() {
    if(!group_)return;
    // Start_567F10 arms step four; the next widget update presents three.
    step_=4;started_=false;cues_.clear();
    cues_.push_back(RaceCountdownCue::ArmStart);
}
void NativeRaceCountdown::Advance(std::int32_t worldTicks) {
    if(!group_)return;
    currentTick_=worldTicks;
    if(worldTicks==0 || worldTicks==std::numeric_limits<std::int32_t>::max()) {
        group_->SelectScript(0x0016a259u);startTick_=0;return;
    }
    if(step_<0)return;
    if(step_!=4) {
        const auto delta=std::bit_cast<std::int32_t>(
            std::bit_cast<std::uint32_t>(worldTicks)-std::bit_cast<std::uint32_t>(startTick_));
        const bool reached=math::WithPrecision([&]<class Real> {
            return math::IntegerFloatProduct<Real>(delta,.00025f)>=(step_==0?6.f:1.f);
        });
        if(!reached)return;
    }
    // StepDown5679B0 resets its origin, discarding overshoot at every digit.
    --step_;startTick_=step_<0?0:worldTicks;Publish();
    if(step_==3)cues_.push_back(RaceCountdownCue::ThreeTwoOne);
    else if(step_==0){started_=true;cues_.push_back(RaceCountdownCue::Go);}
    else if(step_==-1)cues_.push_back(RaceCountdownCue::Hide);
}
void NativeRaceCountdown::Publish() {
    if(!group_)return;
    if(step_<0){group_->SelectScript(0x0016a259u);return;}
    constexpr std::uint32_t scripts[]{0x535u,0xce01u,0xe479u,0x03c3c2f7u};
    if(step_>3)return;
    group_->flags=(group_->flags&~1u)|0x02400000u;
    group_->SelectScript(scripts[step_]);
    for(auto* text:{digit_,shadow_}) {
        text->flags=(text->flags&~2u)|0x00400000u;
        if(step_==0){text->text.clear();text->textHash=0x61223ab5u;}
        else {text->text.assign(1,char16_t(u'0'+step_));text->textHash=0xffffffffu;}
    }
}
float NativeRaceCountdown::RemainingSeconds() const {
    if(step_==4)return 3;
    if(step_<=0)return 0;
    const auto delta=std::bit_cast<std::int32_t>(
        std::bit_cast<std::uint32_t>(currentTick_)-std::bit_cast<std::uint32_t>(startTick_));
    return math::WithPrecision([&]<class Real> {
        return math::StoreCalculation32(math::RoundCalculation<Real>(
            math::Calculation(step_)-math::IntegerFloatProduct<Real>(delta,.00025f)));
    });
}
bool NativeRaceCountdown::TakeStarted() {return std::exchange(started_,false);}
}
