#include "game/world/weather/rain_levels.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/native_transcendentals.h"
#include "game/math/legacy/lengthof.h"
#include <bit>
namespace nfs::math {void NormaliseThree(float*,const float*);}
namespace nfs::world {
namespace {
using math::Calculation;
template<class Real> Calculation R(Calculation x){return math::RoundCalculation<Real>(x);}
template<class Real> float F(Calculation x){return math::StoreCalculation32(R<Real>(x));}
}
void StepRainWanderingMarks(RainLevelState& s,RainFrameState& frame,RainLevelRuntime& rt) {
    AdvanceRainMarks(s.marks,frame.drift.fraction,{rt.frame.seconds,rt.motion,rt.cameraMode,
        bool(rt.freezeMarks),bool(rt.disableMarks),rt.frame.randomSeed,
        rt.tuning.markSpeed,rt.tuning.markAdvance,rt.tuning.markThreshold});
}
void AdvanceRainMarks(RainDropList& marks,float rainFraction,const RainMarkRuntime& rt) {
    math::WithPrecision([&]<class Real>(){
        const float dt=rt.seconds;
        // The original reads motion at frame+200, supplied by the live owner.
        const float* motion=rt.motion;
        const auto squared=R<Real>(R<Real>(Calculation(motion[2])*motion[2])+R<Real>(Calculation(motion[0])*motion[0]));
        const float speed=F<Real>(R<Real>(nfs::SquareRoot(R<Real>(squared+R<Real>(Calculation(motion[1])*motion[1]))))*rt.speedScale);
        marks.count=rt.disabled?0:(rainFraction!=0?(rt.cameraMode>=3?10:20):0);
        for(int i=0;i<marks.count;++i){
            auto& mark=marks.drops[i];
            if(!rt.freeze)mark.elapsed=F<Real>(Calculation(mark.elapsed)-dt);
            if(!(mark.elapsed>0)){
                mark.elapsed=mark.duration;
                mark.x=math::StoreCalculation32(math::RandomScaledFrom_45d9e0(1,&rt.randomSeed));
                mark.y=math::StoreCalculation32(math::RandomScaledFrom_45d9e0(1,&rt.randomSeed));
            }else{
                const float reached=F<Real>(R<Real>(R<Real>(Calculation(rt.advance)*mark.velocity)*dt)+mark.y);mark.y=reached;
                if(reached>1||mark.x>1||mark.x<0)mark.elapsed=0;
                else{
                    float heading[3]{F<Real>(Calculation(mark.x)-.5f),F<Real>(Calculation(reached)-.1f),0};math::NormaliseThree(heading,heading);
                    mark.x=F<Real>(R<Real>(Calculation(heading[0])*speed)+mark.x);
                }
                if(speed>rt.threshold){
                    int next=std::bit_cast<int>(mark.tag+1u)&std::bit_cast<int>(0x80000003u);
                    if(next<0){--next;next|=std::bit_cast<int>(0xfffffffcu);++next;}mark.tag=std::bit_cast<unsigned>(next);
                }
            }
        }
    });
}
void StepRainLevels(RainLevelState& s,RainFrameState& frame,RainScatterState& scatter,RainLevelRuntime& rt) {
    if(rt.frame.gameMode!=6)return;
    const float delta=rt.frame.seconds;
    if(rt.services.Ready()){
        math::WithPrecision([&]<class Real>(){
            for(unsigned i=0;i<3;++i)rt.screenScratch[i]=math::StoreCalculation32(Calculation(s.counters[i]));
            rt.screenScratch[3]=128;
            if(rt.cameraMode>=3&&frame.drift.fraction>0)rt.screenScratch[4]=F<Real>(Calculation(s.secondary)*rt.tuning.screenScale);
            else rt.screenScratch[4]=s.secondary;
            rt.screenScratch[19]=0;
        });
        rt.services.SubmitScreenLevels(rt.screenScratch);PublishRainBatch(frame,scatter,rt.render);return;
    }
    StepRainWanderingMarks(s,frame,rt);
    math::WithPrecision([&]<class Real>(){
        const auto wound=R<Real>(R<Real>(Calculation(rt.tuning.angularSpeed)*delta)+rt.angle);
        rt.angle=F<Real>(wound);if(wound>360)rt.angle=0;
        if(!rt.render.enabled){
            frame.otherRoof=frame.solidRoof=0;const unsigned answer=rt.services.QueryShelter();frame.solidRoof=answer;
            if(answer&2){frame.otherRoof=1;frame.solidRoof=0;}if(frame.solidRoof)frame.solidRoof=1;
            frame.drift.fraction=0;s.eased=0;return;
        }
        if(rt.forced)s.eased=1;
        else{
            if(rt.frame.gameMode!=6){s.target=1;return;}
            s.target=frame.drift.fraction==0?0:1;
        }
        const Calculation target=s.target;const float held=s.eased;
        const auto eased=R<Real>(R<Real>(R<Real>(target-held)*rt.tuning.ease)+held);s.eased=F<Real>(eased);
        if(!(target>held)&&eased<.05f)s.eased=0;
        if(rt.fieldReady&&rt.terrainReady){
            const float sampled=WeatherIntensityAt(rt.field,rt.render.position[0],rt.render.position[1]);s.intensity=sampled;
            s.height=sampled>0?sampled:WeatherTerrainHeightAt(rt.field,rt.render.position[0],rt.render.position[1]);
            if(rt.cameraMode>=3)s.intensity=F<Real>(Calculation(s.intensity)*.125f);
        }
        const float dt=delta==0?.001f:delta;
        const auto inverse=R<Real>(Calculation(1)/dt);
        const auto moved=R<Real>(R<Real>(R<Real>(Calculation(s.intensity)-frame.drift.fraction)/R<Real>(inverse*rt.tuning.primaryTime))+frame.drift.fraction);
        frame.drift.fraction=F<Real>(moved);if(s.intensity==0&&moved<.01f)frame.drift.fraction=0;if(frame.drift.fraction>1)frame.drift.fraction=1;
        const auto second=R<Real>(R<Real>(R<Real>(Calculation(s.height)-s.secondary)/R<Real>(inverse*rt.tuning.secondaryTime))+s.secondary);
        s.secondary=F<Real>(second);if(s.height==0&&second<R<Real>(Calculation(rt.secondaryFloor)+.01f))s.secondary=rt.secondaryFloor;if(s.secondary>1)s.secondary=1;
        if(rt.forced)frame.drift.fraction=rt.tuning.forcedFraction;
        SetRainFraction(frame.drift,frame.drift.fraction);frame.quotas[1]=static_cast<unsigned>(frame.drift.angles[1]);s.scatterReady=1;
        UpdateRainFrame(frame,rt.frame);
        if(frame.roof){scatter.zone=frame.roof->boundary;scatter.zoneKind=frame.roof->kind;
            for(unsigned i=0;i<4;++i)scatter.bounds[i]=frame.roof->bounds[i];}
        PublishRainBatch(frame,scatter,rt.render);
        const auto* holder=rt.visibleHolder;
        if(!holder||(!holder->solidRoof&&!holder->otherRoof)){s.scatterPhase=0;return;}
        switch(s.scatterPhase){
        case 0:
            s.scatterPhase=2;ProbeRainBoundary(scatter,rt.render);PublishRainFacingSegment(scatter,rt.facingSink,rt.render);
            for(unsigned i=0;i<200;++i)PlaceRainScatterPoint(frame,scatter,i,true,rt.render);
            RenderRainScatter(frame,scatter,frame.drift.fraction,rt.render);break;
        case 2:s.scatterPhase=1;[[fallthrough]];
        case 1:PublishRainFacingSegment(scatter,rt.facingSink,rt.render);RenderRainScatter(frame,scatter,frame.drift.fraction,rt.render);break;
        case 3:s.scatterPhase=1;[[fallthrough]];
        default:RenderRainScatter(frame,scatter,frame.drift.fraction,rt.render);break;
        }
    });
}
}
