#include "game/init/events/event_timing.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/transforms/transform.h"
#include "game/sim/clock.h"
#include <bit>
#include <cstring>
namespace nfs::init {
namespace {
typedef unsigned Word __attribute__((may_alias));
unsigned FloatWord(const volatile float& value) {
    return reinterpret_cast<const volatile Word&>(value);
}
}
void CompleteEngineSoundEvent(TimingEventView event,EventTimingRuntime& runtime){
    event.vtable=runtime.soundVtable;
    const unsigned handle=event.handle;auto& owners=runtime.owners;
    if(handle)if(void* object=owners.BoundObject(handle))if(owners.SimActive(object))
        if(void* face=owners.EngineInterface(object))if(owners.EngineEnabled(face))
            if(owners.EngineValue(face)<=0)if(volatile unsigned char* flag=owners.SoundFlag(owners.SimId(object)))*flag=1;
    event.vtable=runtime.baseVtable;
}
void CompleteTimedStopEvent(TimingEventView event,EventTimingRuntime& runtime){
    event.vtable=runtime.stopVtable;const unsigned handle=event.handle;
    if(handle)if(void* object=runtime.owners.ClientObject(handle)){
        const TimedStopCall stop=runtime.owners.CaptureStop(object);
        const float elapsed=math::StoreCalculation32(sim::SimulationClock::ElapsedSeconds());
        stop.function(stop.object,elapsed);
    }
    event.vtable=runtime.baseVtable;
}
void CompleteMomentEvent(TimingEventView event,EventTimingRuntime& runtime){
    event.vtable=runtime.momentVtable;const unsigned handle=event.handle;auto& owners=runtime.owners;
    if(handle)if(void* object=owners.CarObject(handle))if(unsigned key=owners.ObjectKey(object))
        if(void* cause=owners.CauseObject(key))if(void* face=owners.CauseInterface(cause))if(owners.CauseActive(face))
            runtime.lastMoment=math::StoreCalculation32(sim::SimulationClock::ElapsedSeconds());
    event.vtable=runtime.baseVtable;
}
void CompleteExplosionEvent(ExplosionTimingView input,EventTimingRuntime& runtime){
    math::WithPrecision([&]<class Real>() {
        using Number=math::Calculation;
        input.event.vtable=runtime.explosionVtable;auto& owners=runtime.owners;
        do {
            const unsigned handle=input.event.handle;if(!handle)break;
            void* object=owners.CarObject(handle);if(!object)break;
            if(input.lifetime<=0||input.interval<=0)break;
            const Number ratio=math::RoundCalculation<Real>(Number(input.lifetime)/input.interval);
            const float storedRatio=math::StoreCalculation32(ratio);
            if(ratio>30)break;
            const Number step=sim::SimulationClock::StepSeconds();
            if(math::RoundCalculation<Real>(step+step)>storedRatio)break;
            if(input.elapsed>=input.lifetime)break;
            float matrix[16];owners.ObjectTransform(object,matrix);float position[3];std::memcpy(position,matrix+12,sizeof position);
            if(input.part!=runtime.nullPartKey){
                void* parts=owners.ObjectParts(object);if(!parts)break;
                void* part=owners.FindPart(parts,input.part);if(!part)break;
                float offset[3];owners.PartOffset(part,offset);math::TransformPoint(offset,matrix,position);
            }
            unsigned flags=input.expanded?7:3;if(input.withoutSecond)flags&=~2u;if(input.withoutFirst)flags&=~1u;
            const ExplosionEventCommand command{FloatWord(input.interval),FloatWord(input.elapsed),
                FloatWord(input.lifetime),position,input.event.handle,input.first!=0,input.second!=0,flags};
            owners.PublishExplosion(command);
        }while(false);
        input.event.vtable=runtime.baseVtable;
    });
}
}
