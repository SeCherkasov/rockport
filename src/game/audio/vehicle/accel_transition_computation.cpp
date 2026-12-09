#include "game/audio/vehicle/accel_transition_computation.h"
#include "game/audio/controllers/engine_sound_computation.h"
#include "game/math/precision_arithmetic.h"
#include <bit>
#include <cstring>
namespace nfs::audio {
void BindAccelerationTransition(AccelTransitionRuntime& self, EngineSoundStateSource& output) {
    output.transitionState=&self.state;
    output.transitionRpm=&self.rpm.value;
    output.transitionTorque=&self.torque.value;
}
namespace {
unsigned Word(const float& value) { unsigned word; std::memcpy(&word,&value,4); return word; }
void Store(float& value,unsigned word) { std::memcpy(&value,&word,4); }
float Loaded(float value) {
    volatile math::Calculation held=value;
    return math::StoreCalculation32(held);
}
void ResetRamp(InterpolationLine& line,float from,float to,float seconds,int shape) {
    line.duration=seconds;line.shape=shape;line.to=to;line.complete=0;
    line.elapsed=0;line.from=from;line.value=from;
}
}
// 0x004b47a0: direct assignments use seconds, unlike Initialize's millisecond input.
void BeginAccelerationTransition(AccelTransitionRuntime& self) {
    math::WithPrecision([&]<class Real> {
        const float sample=Loaded(self.source->car->rpm);
        const float raised=math::StoreCalculation32(math::RoundCalculation<Real>(
            math::Calculation(self.source->car->rpm)+1000.f));
        ResetRamp(self.rpm,raised,sample,.5f,5);
        self.state=AccelTransitionState::Acceleration;
        ResetRamp(self.gain,.8f,0,.2f,0);
        *self.shifting.acceleration=1;
        ResetRamp(self.torque,100,100,.01f,0);
        Store(self.lastBeginTime,Word(*self.clock));
    });
}
// 0x004b4830: FILD's unsigned adjustment precedes the RPM addition.
void BeginIdleTransition(AccelTransitionRuntime& self) {
    Store(self.lastBeginTime,Word(*self.clock));
    self.state=AccelTransitionState::IdleRise;
    math::WithPrecision([&]<class Real> {
        using Wide=math::Calculation;
        const auto r=[](Wide value){return math::RoundCalculation<Real>(value);};
        const float sample=Loaded(self.source->car->rpm);
        const auto* record=self.idle;
        const int signedOffset=std::bit_cast<int>(record->rpmOffset);
        Wide offset=signedOffset;
        if(signedOffset<0)offset=r(offset+4294967296.f);
        const float raised=math::StoreCalculation32(r(offset+self.source->car->rpm));
        const Wide seconds=math::IntegerFloatProduct<Real>(record->riseMilliseconds,.001f);
        ResetRamp(self.rpm,sample,raised,seconds<=0?.01f:math::StoreCalculation32(seconds),0);
        const auto* second=self.idle;
        const float level=Loaded(second->gain);
        const Wide gainSeconds=math::IntegerFloatProduct<Real>(second->riseMilliseconds,.001f);
        ResetRamp(self.gain,0,level,gainSeconds<=0?.01f:math::StoreCalculation32(gainSeconds),0);
        const float torqueTo=Loaded(self.source->car->torque);
        const float torqueFrom=Loaded(self.source->car->torque);
        ResetRamp(self.torque,torqueFrom,torqueTo,.01f,0);
    });
}
bool CanBeginAccelerationTransition(const AccelTransitionRuntime& self) {
    return math::WithPrecision([&]<class Real> {
        if(math::RoundCalculation<Real>(math::Calculation(self.source->car->slip)-self.source->mixerSlip)<30.f)return false;
        if(self.state!=AccelTransitionState::Inactive)return false;
        if(self.shifting.state && *self.shifting.state!=0)return false;
        if(self.source->car->rpm<3000.f)return false;
        if(math::RoundCalculation<Real>(math::Calculation(*self.clock)-self.lastBeginTime)<2.f)return false;
        return self.source->vehicleKind==1 || int(self.source->car->surface)>=3;
    });
}
bool CanPlayTransitionEngineOff(const AccelTransitionRuntime& self) {
    return self.state==AccelTransitionState::Inactive &&
        (!self.shifting.state || *self.shifting.state==0) &&
        !(self.source->car->rpm<6000.f) && int(self.source->car->surface)>=3;
}
bool CanBeginIdleTransition(AccelTransitionRuntime& self) {
    if(PhysicsSoundVelocityMph(*self.source->telemetry)>15.f)return false;
    return math::WithPrecision([&]<class Real> {
        if(math::RoundCalculation<Real>(math::Calculation(self.source->car->slip)-self.source->mixerSlip)<30.f)return false;
        if(self.source->engineBusy)return false;
        if(self.state!=AccelTransitionState::Inactive)return false;
        if(self.shifting.state && *self.shifting.state!=0)return false;
        if(self.source->car->surface!=2)return false;
        if(self.source->car->rpm>1500.f)return false;
        return !self.services->CinematicActive();
    });
}
void UpdateTransitionRpm(AccelTransitionRuntime& self,unsigned step) {
    if(unsigned(self.state)-1u>3u)return;
    if(self.state==AccelTransitionState::IdleRise) {self.rpm.Advance(step);return;}
    if(self.state==AccelTransitionState::Release) {
        self.rpm.AdvanceTo(step,Word(self.source->car->rpm));return;
    }
    const float sample=Loaded(self.source->car->rpm);
    self.rpm.to=sample;self.rpm.Advance(step);
    if(self.rpm.complete)self.rpm.value=sample;
}
void UpdateTransitionTorque(AccelTransitionRuntime& self,unsigned step) {
    if(unsigned(self.state)-1u>3u)return;
    const float sample=Loaded(self.source->car->torque);
    self.torque.to=sample;self.torque.Advance(step);
    if(self.torque.complete)self.torque.value=sample;
    if(self.torque.complete) {
        const unsigned endpoint=Word(self.source->car->torque);
        self.torque.Initialize(endpoint,endpoint,0,0);
    }
}
void AdvanceAccelerationTransitions(AccelTransitionRuntime& self,volatile unsigned& argument) {
    const unsigned step=argument;
    self.gain.Advance(step);UpdateTransitionRpm(self,step);UpdateTransitionTorque(self,step);
    if(self.state==AccelTransitionState::Inactive)return;
    if(!self.source->car->sliding && self.state!=AccelTransitionState::Release) {
        const int length=self.services->ReleaseMilliseconds();
        const unsigned target=Word(self.source->car->rpm);argument=target;
        const float sampled=math::StoreCalculation32(self.services->MixerRpm());
        self.rpm.Initialize(Word(sampled),target,length,5);
        self.state=AccelTransitionState::Release;
        const int gainLength=self.services->ReleaseMilliseconds();
        self.gain.Initialize(Word(self.gain.value),0,gainLength,0);
    }
    // Attribute/mixer callbacks can change the state observed by this repeated guard.
    if(!self.source->car->sliding && self.state!=AccelTransitionState::Release) {
        self.state=AccelTransitionState::Release;
        const unsigned target=Word(self.source->car->rpm);argument=target;
        const float sampled=math::StoreCalculation32(self.services->MixerRpm());
        self.rpm.Initialize(Word(sampled),target,100,0);
        self.gain.Initialize(Word(self.gain.value),0,100,0);
    }
    if(unsigned(self.state)-1u>3u)return;
    if(self.state==AccelTransitionState::IdleRise) {
        if(!self.rpm.complete)return;
        self.state=AccelTransitionState::IdleSettle;
        const int length=self.idle->settleMilliseconds;
        const unsigned target=Word(self.source->car->rpm);
        self.rpm.Initialize(Word(self.rpm.value),target,length,0);
        self.gain.Initialize(Word(self.gain.value),0,self.idle->settleMilliseconds,0);
        return;
    }
    if(self.rpm.complete)self.state=AccelTransitionState::Inactive;
}
void UpdateAccelerationTransition(AccelTransitionRuntime& self,const volatile unsigned& step) {
    if(self.source->ownerKind==3)return;
    const auto previous=self.grounded;self.transient=0;self.wasGrounded=previous;
    self.grounded=self.source->car->sliding;self.transient=0;
    if(self.grounded) {
        if(!previous) {
            if(CanBeginIdleTransition(self))BeginIdleTransition(self);
            else if(CanBeginAccelerationTransition(self))BeginAccelerationTransition(self);
        }
        if(self.grounded) {volatile unsigned argument=step;AdvanceAccelerationTransitions(self,argument);return;}
    }
    if(self.wasGrounded && CanPlayTransitionEngineOff(self))*self.shifting.engineOff=1;
    volatile unsigned argument=step;AdvanceAccelerationTransitions(self,argument);
}
}
