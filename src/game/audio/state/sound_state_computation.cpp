#include "game/audio/state/sound_state_computation.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/native_transcendentals.h"
#include <bit>
#include <cstring>
namespace nfs::audio {
namespace {
using Wide = math::Calculation;
template<class Real> Wide R(Wide v) { return math::RoundCalculation<Real>(v); }
template<class Real> Wide Length(const float* v, unsigned a, unsigned b, unsigned c) {
    const Wide x=v[a], y=v[b], z=v[c];
    return R<Real>(::nfs::SquareRoot(R<Real>(R<Real>(R<Real>(x*x)+R<Real>(y*y))+R<Real>(z*z))));
}
void Copy(float& to, const float& from) { std::memcpy(&to,&from,4); }
}
// 0x004b1040. The timer comparisons retain the wide result after FST32.
void UpdateSoundStateTrigger(SoundStateTrigger& self, unsigned sample, unsigned elapsedBits) {
    self.samples.Record(sample);
    self.samples.Recalculate();
    const float elapsed=std::bit_cast<float>(elapsedBits);
    Copy(self.lastValue,self.samples.mean);
    math::WithPrecision([&]<class Real> {
        const Wide level=R<Real>(Wide(self.samples.mean)*self.gain);
        if (self.active==0) {
            if (level>R<Real>(Wide(self.activationThreshold)*self.gain)) {
                self.active=1; Copy(self.holdRemaining,self.releaseDelay); return;
            }
            if (!(level>R<Real>(Wide(self.gain)*self.releaseThreshold))) {
                Copy(self.delayRemaining,self.activationDelay); return;
            }
            const Wide left=R<Real>(Wide(self.delayRemaining)-elapsed);
            self.delayRemaining=math::StoreCalculation32(left);
            if(left<0) { self.active=1; Copy(self.holdRemaining,self.releaseDelay); }
        } else {
            if(R<Real>(Wide(self.gain)*self.releaseThreshold)<level) {
                Copy(self.holdRemaining,self.releaseDelay); return;
            }
            const Wide left=R<Real>(Wide(self.holdRemaining)-elapsed);
            self.holdRemaining=math::StoreCalculation32(left);
            if(left<0) { self.active=0; Copy(self.delayRemaining,self.activationDelay); }
        }
    });
}
void PushSoundState(SoundStateRuntime& self,unsigned state) {
    std::memcpy(&self.stateTimestampBits,self.clock,4);
    self.previousState=self.currentState;
    self.currentState=state; self.stateChanged=1;
}
void ReadSoundStateReadiness(const SoundStateRuntime& self,char* flags) {
    flags[1]=0;
    math::WithPrecision([&]<class Real> {
        const Wide speed=R<Real>(Length<Real>(self.telemetry->velocity,0,1,2)*2.23699f);
        flags[2]=speed<5;
    });
    flags[3]=self.triggers[2].active!=0; flags[4]=self.triggers[3].active!=0;
    flags[5]=self.triggers[3].active!=0 && self.triggers[0].active!=0;
    flags[6]=self.triggers[3].active!=0 && self.triggers[1].active!=0;
}
// 0x004ba7b0, including the unordered fall-through of the timed guards.
void SelectSoundState(SoundStateRuntime& self) {
    self.stateChanged=0; char flags[8]; ReadSoundStateReadiness(self,flags);
    math::WithPrecision([&]<class Real> {
        const Wide now=*self.clock, since=std::bit_cast<float>(self.stateTimestampBits);
        const auto push=[&](unsigned state){PushSoundState(self,state);};
        switch(self.currentState) {
        case 0: push(flags[1]?1:3); return;
        case 1: if(!flags[1])push(3); return;
        case 2: if(flags[3])push(3); return;
        case 3:
            if(R<Real>(now-1.f)<since)return;
            if(flags[5])push(5); else if(flags[6])push(6); else if(flags[4])push(4); else if(flags[2])push(2);
            return;
        case 4:
            if(R<Real>(now-.5f)<since)return;
            if(flags[5])push(5); else if(flags[6])push(6); else if(flags[3]&&!flags[4])push(3);
            return;
        case 5: case 6:
            if(R<Real>(now-.5f)<since)return;
            if(flags[4])push(4); else if(flags[3])push(3);
            return;
        default: return;
        }
    });
}
// 0x004c4380: both square roots remain wide until their difference is stored.
void UpdateSoundStateTriggers(SoundStateTrigger (&triggers)[5],SoundStateUpdateSource& source,unsigned elapsed) {
    math::WithPrecision([&]<class Real> {
        const Wide turned=math::IntegerFloatProduct<Real>(source.Heading(),.005493248f);
        float heading=math::StoreCalculation32(turned);
        if(turned>180.f)heading=math::StoreCalculation32(R<Real>(Wide(heading)-360.f));
        UpdateSoundStateTrigger(triggers[0],std::bit_cast<unsigned>(heading),elapsed);
        UpdateSoundStateTrigger(triggers[1],std::bit_cast<unsigned>(heading),elapsed);
        auto motion=source.Motion();
        float difference=math::StoreCalculation32(R<Real>(Length<Real>(motion.velocity,0,1,2)-Length<Real>(motion.previousVelocity,1,2,0)));
        UpdateSoundStateTrigger(triggers[2],std::bit_cast<unsigned>(difference),elapsed);
        motion=source.Motion();
        difference=math::StoreCalculation32(R<Real>(Length<Real>(motion.velocity,0,1,2)-Length<Real>(motion.previousVelocity,0,1,2)));
        UpdateSoundStateTrigger(triggers[3],std::bit_cast<unsigned>(difference),elapsed);
        UpdateSoundStateTrigger(triggers[4],source.SlipBits(),elapsed);
    });
}
void UpdateSoundState(SoundStateRuntime& self,unsigned elapsed) {
    struct Source final : SoundStateUpdateSource {
        SoundStateRuntime& state;
        explicit Source(SoundStateRuntime& value):state(value) {}
        unsigned short Heading() override {return state.telemetry->heading;}
        SoundStateMotion Motion() override {
            const auto* telemetry=state.telemetry;
            return {telemetry->velocity,telemetry->previousVelocity};
        }
        unsigned SlipBits() override {
            unsigned word;std::memcpy(&word,&state.telemetry->slip,4);return word;
        }
    } source(self);
    UpdateSoundStateTriggers(self.triggers,source,elapsed);
    SelectSoundState(self);
}
}
