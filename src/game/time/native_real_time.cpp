#include "game/time/native_real_time.h"
#include "game/time/published_clock_ticks.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/runtime/frame_timing_numeric.h"
#include "game/runtime/frame.h"
#include <bit>
namespace nfs::copy {std::int32_t realTimeTicks=1;}
namespace nfs::time {
namespace {NativeRealTimePublication publication;NativePresentedFrameClock presentedClock;float frameLimit=4;}
void AdvanceNativeRealTime(float frameSeconds){
    math::WithPrecision([&]<class Real>(){
        // 65C6D1..65C700: spill only the new fractional carry. The CRT
        // conversion consumes the low word of the original int64 result.
        const auto due=math::RoundCalculation<Real>(math::Calculation(frameSeconds)+publication.remainder);
        const int raw=math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(due*60.f));
        const auto consumed=math::IntegerFloatProduct<Real>(raw,std::bit_cast<float>(0x3c888889u));
        publication.remainder=math::StoreCalculation32(math::RoundCalculation<Real>(due-consumed));
        const int step=raw==0?1:raw;
        copy::realTimeTicks=std::bit_cast<int>(std::bit_cast<unsigned>(copy::realTimeTicks)+std::bit_cast<unsigned>(step));
        publication.frameTicks=step;publication.publishedTicks=copy::realTimeTicks;
        // 65C709..65C74D: this is per-frame rounding, not a rescaled
        // accumulated world clock. In particular it advances while paused.
        const auto scaled=math::RoundCalculation<Real>(math::Calculation(frameSeconds)*4000.f);
        const int delta=math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(scaled+.5f));
        copy::publishedWallClockTicks=std::bit_cast<int>(std::bit_cast<unsigned>(copy::publishedWallClockTicks)+std::bit_cast<unsigned>(delta));
        ++publication.frames;
    });
}
const NativeRealTimePublication& ReadNativeRealTime(){return publication;}
bool NativePresentedFrameClock::Prepare(Stamp now,float simulationStep,float limit,unsigned frame){
    if(pending_)return false;
    raw_=anchored_?std::chrono::duration<float>(now-previous_).count():0.f;
    previous_=now;anchored_=true;
    struct Services final:game::FrameTimeServices {
        float scale,limit;
        Services(float step,float value):scale(game::SimulationBudgetStep(1.f/60.f,step)),limit(value){}
        bool Playing()override{return false;}
        unsigned ReadReplay(unsigned,unsigned)override{return 0;}
        bool Pending()override{return false;}
        float BudgetScale()override{return scale;}
        float Limit()override{return limit;}
        void Record(unsigned,unsigned)override{}
    } services(simulationStep,limit);
    game::PrepareFrameTicks(raw_,frame,carry_,ticks_,seconds_,services);
    pending_=true;return true;
}
bool NativePresentedFrameClock::Complete(){if(!pending_)return false;pending_=false;return true;}
void AnchorNativePresentedFrames(NativePresentedFrameClock::Stamp value){presentedClock.Anchor(value);}
bool PrepareNativePresentedFrame(float step){return presentedClock.Prepare(std::chrono::steady_clock::now(),step,frameLimit,publication.frames);}
void CompleteNativePresentedFrame(){if(presentedClock.Complete())AdvanceNativeRealTime(presentedClock.Seconds());}
void AbortNativePresentedFrame(){presentedClock.Abort();}
float NativeFrameElapsedSeconds(){return presentedClock.Seconds();}
void NativeNisFrameTimeLimit::Begin(){if(!active_){saved_=frameLimit;frameLimit=7;active_=true;}}
void NativeNisFrameTimeLimit::Finish(){if(active_){frameLimit=saved_;active_=false;}}
float NativeFrameTimeLimit(){return frameLimit;}
}
