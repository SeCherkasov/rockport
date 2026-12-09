#pragma once
#include "core/original.h"
#include "game/math/calculation.h"
namespace nfs::init {
typedef void* TimingEventVtable __attribute__((may_alias));
struct TimingEventView {
    TimingEventVtable volatile& vtable;
    const volatile unsigned& handle;
};
using TimedStopFunction = void NFS_THISCALL(void*, float);
struct TimedStopCall {void* object;TimedStopFunction* function;};
struct ExplosionEventCommand {
    unsigned interval,elapsed,lifetime;
    const float* position;
    unsigned handle;
    bool first,second;
    unsigned flags;
};
class EventTimingOwners {
public:
    virtual void* BoundObject(unsigned handle)=0;
    virtual bool SimActive(void*)=0;
    virtual void* EngineInterface(void*)=0;
    virtual bool EngineEnabled(void*)=0;
    virtual math::Calculation EngineValue(void*)=0;
    virtual unsigned SimId(void*)=0;
    virtual volatile unsigned char* SoundFlag(unsigned id)=0;
    virtual void* ClientObject(unsigned handle)=0;
    virtual TimedStopCall CaptureStop(void*)=0;
    virtual void* CarObject(unsigned handle)=0;
    virtual unsigned ObjectKey(void*)=0;
    virtual void* CauseObject(unsigned key)=0;
    virtual void* CauseInterface(void*)=0;
    virtual bool CauseActive(void*)=0;
    virtual void ObjectTransform(void*,float*)=0;
    virtual void* ObjectParts(void*)=0;
    virtual void* FindPart(void*,unsigned)=0;
    virtual void PartOffset(void*,float*)=0;
    // Sends the actual synchronous ExplosionParams record; position is borrowed.
    virtual void PublishExplosion(const ExplosionEventCommand&)=0;
    virtual ~EventTimingOwners()=default;
};
struct EventTimingRuntime {
    EventTimingOwners& owners;
    void* baseVtable;
    void* soundVtable;
    void* stopVtable;
    void* explosionVtable;
    void* momentVtable;
    volatile float& lastMoment;
    const volatile unsigned& nullPartKey;
};
struct ExplosionTimingView {
    TimingEventView event;
    const volatile unsigned& part;
    const volatile float& interval;
    const volatile float& lifetime;
    const volatile float& elapsed;
    const volatile unsigned& first;
    const volatile unsigned& second;
    const volatile unsigned& expanded;
    const volatile unsigned& withoutSecond;
    const volatile unsigned& withoutFirst;
};
void CompleteEngineSoundEvent(TimingEventView,EventTimingRuntime&);
void CompleteTimedStopEvent(TimingEventView,EventTimingRuntime&);
void CompleteMomentEvent(TimingEventView,EventTimingRuntime&);
void CompleteExplosionEvent(ExplosionTimingView,EventTimingRuntime&);
#if defined(__i386__)
enum class TimingEventKind {EngineSound,TimedStop,Moment,Explosion};
void RunTimingEventLegacy(void*,TimingEventKind);
#endif
}
