#include "game/audio/vehicle/wheel_sound_computation.h"
#include "game/math/precision_arithmetic.h"
#include <cmath>
#include <cstring>
namespace nfs::audio {
namespace { using Wide=math::Calculation; template<class Real> Wide R(Wide value) {return math::RoundCalculation<Real>(value);} }
// 0x004bb580: only the first ahead product stays wide through both positions.
void UpdateWheelSoundPositions(WheelSoundRuntime& self) {
    if(self.telemetry->carKind==3)return;
    math::WithPrecision([&]<class Real> {
        const auto* source=self.telemetry;
        const Wide first=R<Real>(Wide(self.settings->aheadScale)*source->ahead[0]);
        const float second=math::StoreCalculation32(R<Real>(Wide(self.settings->aheadScale)*source->ahead[1]));
        const float third=math::StoreCalculation32(R<Real>(Wide(self.settings->aheadScale)*source->ahead[2]));
        float up[3];
        for(unsigned j=0;j<3;++j)up[j]=math::StoreCalculation32(R<Real>(Wide(self.settings->upScale)*source->up[j]));
        float here[3];
        here[0]=math::StoreCalculation32(R<Real>(Wide(source->position[0])-first));
        here[1]=math::StoreCalculation32(R<Real>(Wide(source->position[1])-second));
        here[2]=math::StoreCalculation32(R<Real>(Wide(source->position[2])-third));
        self.trailPoint[2]=here[2];self.trailPoint[0]=here[0];self.trailPoint[1]=here[1];
        for(unsigned j=0;j<3;++j)self.trailPoint[j]=math::StoreCalculation32(R<Real>(Wide(up[j])+here[j]));
        here[0]=math::StoreCalculation32(R<Real>(first+source->position[0]));
        here[1]=math::StoreCalculation32(R<Real>(Wide(second)+source->position[1]));
        here[2]=math::StoreCalculation32(R<Real>(Wide(third)+source->position[2]));
        self.leadPoint[2]=here[2];self.leadPoint[0]=here[0];self.leadPoint[1]=here[1];
        for(unsigned j=0;j<3;++j)self.leadPoint[j]=math::StoreCalculation32(R<Real>(Wide(up[j])+here[j]));
    });
}
// 0x004bb6b0: resource ownership is supplied by the runtime, pair selection
// and preservation of the previous two records are part of this controller.
void UpdateWheelSoundSurfaces(WheelSoundRuntime& self) {
    WheelSoundSurface choices[4];for(unsigned j=0;j<4;++j)choices[j]=self.services->Terrain(j);
    const auto middle=choices[1].key==choices[2].key?choices[1]:self.surfaces[1];
    const auto ends=choices[0].key==choices[3].key?choices[0]:self.surfaces[0];
    const auto assign=[&](unsigned slot,const WheelSoundSurface& surface) {
        self.services->AssignSurface(slot,surface); self.surfaces[slot]=surface;
    };
    assign(3,self.surfaces[1]);assign(2,self.surfaces[0]);
    const auto* source=self.telemetry;
    assign(1,source->wheels[1].surfaceKind==2||source->wheels[2].surfaceKind==2?self.services->BlockedSurface():middle);
    source=self.telemetry;
    assign(0,source->wheels[0].surfaceKind==2||source->wheels[3].surfaceKind==2?self.services->BlockedSurface():ends);
}
// 0x004c4b90: lower clamps inspect wide ST0; upper clamps inspect FST32.
void UpdateWheelSoundParameters(WheelSoundRuntime& self) {
    UpdateWheelSoundPositions(self);UpdateWheelSoundSurfaces(self);
    const auto* source=self.telemetry;
    self.endPairActive=source->wheels[0].grounded!=0||source->wheels[3].grounded!=0;
    self.middlePairActive=source->wheels[1].grounded!=0||source->wheels[2].grounded!=0;
    self.middlePairTotals[0]=self.middlePairTotals[1]=self.endPairTotals[0]=self.endPairTotals[1]=0;
    math::WithPrecision([&]<class Real> {
        for(unsigned i=0;i<4;++i) {
            const auto* wheel=&self.telemetry->wheels[i];
            const volatile Wide magnitude=wheel->magnitude;
            self.magnitudes[i]=math::StoreCalculation32(std::fabs(magnitude));
            float pair[2];std::memcpy(pair,wheel->force,8);
            const float reading=wheel->reading;
            const volatile Wide loaded=reading;
            self.trace->reading=math::StoreCalculation32(loaded);
            const auto* config=self.settings;
            const Wide fraction=R<Real>(R<Real>(Wide(reading)-config->inputLow)/R<Real>(Wide(config->inputHigh)-config->inputLow));
            const float stored=math::StoreCalculation32(fraction);
            const float level=!(fraction>0)?0:1.f<stored?1:stored;
            self.trace->flag=0;
            const Wide published=R<Real>(R<Real>(Wide(level)*R<Real>(Wide(config->outputHigh)-config->outputLow))+config->outputLow);
            self.trace->level=math::StoreCalculation32(published);
            self.levels[i]=math::StoreCalculation32(published);
            if(wheel->grounded) {
                float* totals=i==0||i==3?self.endPairTotals:self.middlePairTotals;
                if(i==0||i==3)totals[0]=math::StoreCalculation32(R<Real>(Wide(totals[0])+pair[0]));
                else totals[0]=math::StoreCalculation32(R<Real>(Wide(pair[0])+totals[0]));
                totals[1]=math::StoreCalculation32(R<Real>(Wide(pair[1])+totals[1]));
            }
            const Wide first=R<Real>(Wide(config->forceScale[0])*pair[0]);
            const float firstStored=math::StoreCalculation32(first);
            self.forces[i].longitudinal=!(first>-1023.f)?-1023.f:1023.f<firstStored?1023.f:firstStored;
            const Wide second=R<Real>(Wide(config->forceScale[1])*pair[1]);
            const float secondStored=math::StoreCalculation32(second);
            self.forces[i].lateral=!(second>-1023.f)?-1023.f:1023.f<secondStored?1023.f:secondStored;
        }
    });
}
}
