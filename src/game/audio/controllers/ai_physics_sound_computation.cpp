#include "game/audio/controllers/ai_physics_sound_computation.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/native_transcendentals.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/scalar/sine.h"
#include "game/math/legacy/lengthof.h"
#include <bit>
#include <cmath>
#include <cstring>
namespace nfs::audio {
namespace {
using Wide=math::Calculation;
template<class Real> Wide R(Wide v) {return math::RoundCalculation<Real>(v);}
void Copy(float& to,const float& from) {std::memcpy(&to,&from,4);}
template<class Real> Wide Approach(float here,Wide wanted,float margin) {
    const Wide high=R<Real>(Wide(here)+margin); if(wanted>high)return high;
    const Wide low=R<Real>(Wide(here)-margin); return wanted<low?low:wanted;
}
template<class Real> Wide Velocity(const AIPhysicsSoundRuntime& self) {
    const auto* v=self.stateManager.telemetry->velocity;
    const Wide x=v[0],y=v[1],z=v[2];
    return R<Real>(::nfs::SquareRoot(R<Real>(R<Real>(R<Real>(x*x)+R<Real>(y*y))+R<Real>(z*z))));
}
float StateAcceleration(const AIPhysicsSoundRuntime& self) {return self.stateManager.triggers[2].samples.mean;}
}
// 0x004b5040. The resource tables remain borrowed; only their selection and
// arithmetic belong to the controller. The FST32 copy differs from kept ST0.
math::Calculation GenerateAIPhysicsRPMDelta(AIPhysicsSoundRuntime& self) {
    return math::WithPrecision([&]<class Real> {
        const auto& profile=self.rpmProfiles[self.raceCurve?2:self.alternateCurve?1:0];
        auto& p=self.physics;
        Wide level=R<Real>(R<Real>(Wide(profile.levels[p.surface])*profile.scale)*(p.sliding?1.f:profile.idle));
        const float kept=math::StoreCalculation32(level);
        if(std::bit_cast<int>(p.surface)<=4) {
            const int turned=math::IntegerConversion::ToInt32(R<Real>(R<Real>(Wide(*self.elapsed)*.6666667f)*-65535.f));
            const unsigned short moved=static_cast<unsigned short>(static_cast<unsigned short>(self.phaseAngle)-static_cast<unsigned short>(turned));
            const unsigned wrapped=unsigned(moved)%0xffffu;
            self.phaseAngle=std::bit_cast<short>(static_cast<unsigned short>(wrapped));
            self.phaseModulation=math::StoreCalculation32(R<Real>(math::SineOfPackedAngle(wrapped)*15.f));
            level=R<Real>(Wide(kept)*self.acceleration);
        }
        return R<Real>(level*R<Real>(Wide(*self.elapsed)*33.333336f));
    });
}
void UpdateAIPhysicsAcceleration(AIPhysicsSoundRuntime& self) {
    math::WithPrecision([&]<class Real> {
        const Wide scaled=R<Real>(std::fabs(Wide(StateAcceleration(self)))*std::bit_cast<float>(0x40b1c71cu));
        const float kept=math::StoreCalculation32(scaled);
        Wide value=.1f;
        if(scaled>.1f) {value=kept; if(Wide(1)<kept)value=1;}
        self.acceleration=math::StoreCalculation32(value);
    });
    if(self.source->mode!=0)return;
    self.physics.sliding=self.source->pursuit?1:self.stateManager.currentState==3;
}
int AIPhysicsGearFromSpeed(AIPhysicsSoundRuntime& self) {
    return math::WithPrecision([&]<class Real> {
        int count=math::IntegerConversion::ToInt32(R<Real>(R<Real>(Velocity<Real>(self)*.01f)*9.76f));
        if(count<=2)count=2;
        return self.source->gearLimit<count?self.source->gearLimit:count;
    });
}
void UpdateAIPhysicsGear(AIPhysicsSoundRuntime& self) {
    auto& p=self.physics;
    if(self.source->transmission==0) {p.surface=2; return;}
    const int wanted=AIPhysicsGearFromSpeed(self);
    const int apart=std::bit_cast<int>(p.surface-unsigned(wanted));
    if(apart>=2||apart<=-2) {const int fresh=AIPhysicsGearFromSpeed(self);p.surface=fresh;p.previousSurface=fresh;}
    if(Wide(p.torqueLevel)>9300.f) {
        int gear=AIPhysicsGearFromSpeed(self);if(gear<=3)gear=3;else if(gear>7)gear=7;
        p.surface=gear;
        self.rpmVariation=math::StoreCalculation32(math::RandomScaledFrom_45d9e0(700.f,self.randomSeed));
        self.gearChanges=0;p.previousSurface=p.surface-1u;return;
    }
    if(!(Wide(p.torqueLevel)<self.downshiftLevels[p.surface])||std::bit_cast<int>(p.surface)<=2)return;
    const int reported=AIPhysicsGearFromSpeed(self); const unsigned expected=p.previousSurface;
    p.surface=reported;
    self.stableGearCount=unsigned(reported)==expected?std::bit_cast<int>(unsigned(self.stableGearCount)+1):0;
    if(reported==2 && PhysicsSoundVelocityMph(p.services->Telemetry())>10.f)p.surface=3;
    p.previousSurface=p.surface+1u;
}
void UpdateAIPhysicsRPM(AIPhysicsSoundRuntime& self) {
    math::WithPrecision([&]<class Real> {
        auto& p=self.physics; const unsigned mode=self.source->mode;
        if(mode==0) {
            if(p.sliding) {
                if(StateAcceleration(self)<1.f && PhysicsSoundVelocityMph(p.services->Telemetry())<5.f)
                    p.torqueLevel=math::StoreCalculation32(Approach<Real>(p.torqueLevel,9000.f,self.rpmStep));
                else p.torqueLevel=math::StoreCalculation32(Approach<Real>(p.torqueLevel,10000.f,self.rpmStep));
            } else if(PhysicsSoundVelocityMph(p.services->Telemetry())<3.f)
                p.torqueLevel=math::StoreCalculation32(Approach<Real>(p.torqueLevel,1000.f,50.f));
            else p.torqueLevel=math::StoreCalculation32(Approach<Real>(p.torqueLevel,4000.f,self.rpmStep));
            return;
        }
        const unsigned again=self.source->mode;
        if(again==4||again==5||again==6||again==7) {p.torqueLevel=8000.f;return;}
        const float divisor=self.source->divisor;
        if(divisor!=0.f)p.torqueLevel=math::StoreCalculation32(R<Real>(R<Real>(R<Real>(R<Real>(Wide(3000)/divisor)*10000.f)+self.rpmVariation)+100.f));
    });
}
void UpdateAIPhysicsTorque(AIPhysicsSoundRuntime& self) {
    math::WithPrecision([&]<class Real> {
        auto& p=self.physics;
        p.followedSlip=math::StoreCalculation32(Approach<Real>(p.followedSlip,p.sliding?100.f:0.f,50.f));
    });
}
// 0x004c8b40 drives the real trigger state, arithmetic stages, optional script,
// and the source fields consumed by engine/effect controllers.
void UpdateAIPhysicsSound(AIPhysicsSoundRuntime& self,volatile unsigned& incoming) {
    const unsigned heldStep=incoming;
    UpdateSoundState(self.stateManager,heldStep);
    const int state=std::bit_cast<int>(self.stateManager.currentState);
    self.shifting=state==5||state==6;
    auto& p=self.physics;
    math::WithPrecision([&]<class Real> {
        const float sample=math::StoreCalculation32(R<Real>(Wide(p.services->Telemetry().physicalSlip)*100.f));
        p.wheelAverage.Record(std::bit_cast<unsigned>(sample));p.wheelAverage.Recalculate();
    });
    Copy(p.previousSlip,p.slip);
    self.rpmStep=math::StoreCalculation32(GenerateAIPhysicsRPMDelta(self));
    UpdateAIPhysicsAcceleration(self);
    incoming=p.sliding;
    p.slip=math::WithPrecision([&]<class Real> {return math::StoreCalculation32(math::IntegerFloatProduct<Real>(p.sliding,100.f));});
    UpdateAIPhysicsRPM(self);UpdateAIPhysicsTorque(self);
    p.previousSurface=p.surface;UpdateAIPhysicsGear(self);
    p.previousSurface=p.surface;UpdateAIPhysicsGear(self);
    auto& scripts=p.services->Scripts();
    if(scripts.CinematicActive()) {
        if(scripts.CinematicFeedAvailable()) {
            if(scripts.CinematicFeedAvailable()) {
                const float placed=math::StoreCalculation32(scripts.CinematicPosition());
                StepPhysicsSoundScript(p,placed,0);return;
            }
        }
    } else if(scripts.OverrideEnabled()) {StepPhysicsSoundScript(p,0,std::bit_cast<float>(heldStep));return;}
    Copy(p.services->Output().torque,p.followedSlip);Copy(p.services->Output().rpm,p.torqueLevel);
    incoming=p.sliding;p.services->Output().sliding=p.sliding!=0;
    p.services->Output().surface=p.surface;Copy(p.services->Output().slip,p.slip);
    self.source->state248=self.source->state74;
}
}
