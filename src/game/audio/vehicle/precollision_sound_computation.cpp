#include "game/audio/vehicle/precollision_sound_computation.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/native_transcendentals.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
namespace nfs::audio {
void InitializePreCollisionEffect(PreCollisionRuntime& self) {
    if(self.packedParameters)self.packedParameters[15]=1;
    self.running=self.fading=self.touched=0;
    self.fade.Initialize(0x3f800000u,0x3f800000u,1,0);
}
void BeginPreCollisionFade(PreCollisionRuntime& self) {
    const unsigned from=std::bit_cast<unsigned>(self.fade.value);
    self.fading=1;self.running=0;
    self.fade.Initialize(from,0,130,0);self.cooldown=.4f;
}
void PreCollisionBarrier(PreCollisionRuntime& self,void* subject) {
    if(subject!=self.source->ownerIdentity)return;
    const auto was=self.running;self.touched=1;
    if(was||self.fading)return;
    if(self.cooldown==0) {
        self.running=1;self.fading=0;self.elapsed=0;
        self.fade.Initialize(0x3f800000u,0x3f800000u,1,0);
    }
}
void PreCollisionBarrierHit(PreCollisionRuntime& self,void* subject) {
    if(self.source->hasState && subject==self.source->stateIdentity)BeginPreCollisionFade(self);
}
// 0x004dc8e0: timer subtraction and clamping retain pre-FST32 values.
void UpdatePreCollisionState(PreCollisionRuntime& self,unsigned stepWord) {
    self.fade.Advance(stepWord);
    math::WithPrecision([&]<class Real> {
        using Wide=math::Calculation;
        const auto r=[](Wide value) {return math::RoundCalculation<Real>(value);};
        const float step=std::bit_cast<float>(stepWord);
        const Wide cooldown=r(Wide(self.cooldown)-step);
        self.cooldown=math::StoreCalculation32(cooldown);
        if(cooldown<0)self.cooldown=0;
        self.levels[2]=0;
        if(self.running) {
            self.levels[2]=32767;
            self.elapsed=math::StoreCalculation32(r(Wide(step)+self.elapsed));
            if(self.wrapper==nullptr) {
                const auto* v=self.source->velocity;
                const Wide x=v[0],y=v[1],z=v[2];
                const Wide square=r(r(r(x*x)+r(y*y))+r(z*z));
                const float speed=math::StoreCalculation32(r(::nfs::SquareRoot(square)));
                const Wide sampled=self.speedCurve->Sample(std::bit_cast<unsigned>(speed));
                const float stored=math::StoreCalculation32(sampled);
                const float capped=!(sampled>0)?0:.99f<stored?.99f:stored;
                const Wide level=r(Wide(capped)*127.f);
                const float levelStored=math::StoreCalculation32(level);
                const float clamped=!(level>0)?0:127.f<levelStored?127.f:levelStored;
                const int remainder=*self.counter%3;
                const int whole=math::IntegerConversion::ToInt32(r(math::IntegerFloatProduct<Real>(2,clamped)*-.0078125f));
                const unsigned which=unsigned(remainder)-unsigned(whole)*3u+27u;
                *self.counter=remainder+1;
                void* const stitch=self.services->Fetch(1,which);
                self.wrapper=self.services->Create(stitch);
                const unsigned packet[6]{};
                self.services->Play(*self.wrapper,packet);
            }
            if(!self.touched || self.elapsed>.4f)BeginPreCollisionFade(self);
        }
        if(self.fading && self.fade.value<.01f) {
            if(self.wrapper)self.services->Release(self.wrapper);
            self.wrapper=nullptr;self.fading=0;
        }
    });
}
// 0x004eed00: the exact six scalar words consumed by Stitch::Publish.
void PublishPreCollisionParameters(PreCollisionRuntime& self) {
    StitchEffectVoice* const held=self.wrapper;
    if(held) {
        if(!held->active) {self.services->Release(held);self.wrapper=nullptr;}
        else math::WithPrecision([&]<class Real> {
            unsigned packet[6]{0,32767,4096,0,0,0};
            const auto* packed=self.packedParameters;
            const int level=packed?int((packed[0]>>16)&0x7fff):0;
            packet[1]=unsigned(math::IntegerConversion::ToInt32(math::IntegerFloatProduct<Real>(level,self.fade.value)));
            if(packed) {
                const bool open=self.services->VolumeEnabled();const unsigned word=packed[0];
                if(open)packet[3]=word&0xffffu;
            }
            self.services->Publish(*held,packet);
        });
    }
    self.touched=0;
}
}
