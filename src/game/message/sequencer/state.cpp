#include "game/message/sequencer/event_sequencer.h"
#include "game/message/sequencer/registry_storage.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/stl/algorithms/unsigned_word_bounds.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::message {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}

unsigned SequencerDefinition::FindState(unsigned key) {
    // Count is signed here (643950); the stored values follow the key run.
    const int count = stateCount;
    unsigned* const first = &firstKey;
    unsigned* const last = stl::UnsignedWordEnd(first, static_cast<unsigned>(count));
    unsigned* const found = stl::UnsignedWordLowerBound(first, last, key);
    if (found >= last || *static_cast<const volatile unsigned*>(found) != key) return 0;
    return first[(found - first) + count];
}

void EventSequencerSystem::Reset(unsigned rateBits) {
    auto** const registry = RegisteredSequencerSystems();
    unsigned& registered = RegisteredSequencerCount();
    if (activeSpan != nullptr) {
        unsigned live = registered;
        unsigned index = 0xffffffffu;
        for (unsigned cursor = 0; cursor < live; ++cursor) {
            if (registry[cursor] == this) { index = cursor; break; }
        }
        if (index < live) {
            const unsigned last = live - 1;
            if (index < last) {
                EventSequencerSystem** to = registry + index;
                EventSequencerSystem** from = registry + index + 1;
                unsigned words = last - index;
                __asm__ volatile("rep movsl" : "+D"(to), "+S"(from), "+c"(words) : : "memory");
                live = registered;
            }
            registry[live - 1] = nullptr;
            registered = last;
        }
    }
    StoreWord(this, offsetof(EventSequencerSystem, rate), rateBits);
    SequencerDefinition* const source = definition;
    activeSpan = nullptr;
    StoreWord(this, offsetof(EventSequencerSystem, resumeTime), 0xbf800000u);
    StoreWord(this, offsetof(EventSequencerSystem, progress), 0u);
    StoreWord(this, offsetof(EventSequencerSystem, currentTime), 0xbf800000u);
    nextStateName = 0;
    queuedStateName = 0;
    durationBits = 0;

    const volatile SequencerDefinition& live = *source;
    const unsigned key = live.initialState;
    unsigned* const first = &source->firstKey;
    const unsigned count = static_cast<unsigned>(live.stateCount);
    unsigned* const last = stl::UnsignedWordEnd(first, count);
    unsigned* const found = stl::UnsignedWordLowerBound(first, last, key);
    void* answer = nullptr;
    if (found < last && *static_cast<const volatile unsigned*>(found) == key) {
        answer = reinterpret_cast<void*>(first[static_cast<unsigned>(found - first) +
                                               live.stateCount]);
    }
    state = answer;
    if (answer == nullptr) {
        state = reinterpret_cast<void*>(source->FindState(source->defaultState));
        stateName = source->defaultState;
    } else {
        stateName = source->initialState;
    }
    pending0 = 0;
    pending1 = 0;
    pending2 = 0;
    pending3 = 0;
}

SequencerSpan* EventSequencerSystem::RearmPending() {
    pending0 = 0;
    pending1 = 0;
    pending2 = 0;
    pending3 = 0;
    queuedStateName = nextStateName;
    SequencerSpan* const span = activeSpan;
    if (span != nullptr) __builtin_memcpy(&durationBits, &span->endTime, sizeof(durationBits));
    else durationBits = 0;
    return span;
}

__attribute__((noinline)) bool EventSequencerSystem::UpdateEncoded(unsigned token, unsigned pointBits) {
    float point;
    __builtin_memcpy(&point, &pointBits, sizeof(point));
    if (!(currentTime < point)) return false;
    if (resumeTime >= 0.0f) return false;
    unsigned previousBits;
    __builtin_memcpy(&previousBits, &progress, sizeof(previousBits));
    if (currentTime < 0.0f) progress = 0.0f;
    else progress = static_cast<float>((static_cast<long double>(point) - currentTime) * rate + progress);
    unsigned progressBits;
    __builtin_memcpy(&progressBits, &progress, sizeof(progressBits));
    FireTimedEncoded(previousBits, progressBits);
    SequencerSpan* const span = activeSpan;
    if (span->endTime >= 0.0f && progress >= span->endTime) {
        return TerminateAction(NFS_OBJ(bss_00920414), token, pointBits, 0, 0);
    }
    StoreWord(this, offsetof(EventSequencerSystem, currentTime), pointBits);
    return false;
}
}  // namespace nfs::message

namespace nfs::init {
unsigned NFS_THISCALL FindState_643950(void* self, unsigned key) {
    return static_cast<message::SequencerDefinition*>(self)->FindState(key);
}
void NFS_THISCALL EventSequencer_System_InternalReset(void* self, unsigned, unsigned marker) {
    static_cast<message::EventSequencerSystem*>(self)->Reset(marker);
}
void* NFS_THISCALL RearmCounters(void* self) {
    return static_cast<message::EventSequencerSystem*>(self)->RearmPending();
}
bool NFS_THISCALL EventSequencer_System_Update(void* self, unsigned token, float point) {
    unsigned pointBits;
    __builtin_memcpy(&pointBits, &point, sizeof(pointBits));
    return static_cast<message::EventSequencerSystem*>(self)->UpdateEncoded(token, pointBits);
}
}
NFS_BIND_CODE(0x00643950, nfs::init::FindState_643950);
NFS_DIAGNOSTIC_CODE(0x00643950, nfs::init::FindState_643950);
NFS_BIND_CODE(0x00644480, nfs::init::EventSequencer_System_InternalReset);
NFS_DIAGNOSTIC_CODE(0x00644480, nfs::init::EventSequencer_System_InternalReset);
NFS_BIND_CODE(0x00627670, nfs::init::RearmCounters);
NFS_DIAGNOSTIC_CODE(0x00627670, nfs::init::RearmCounters);
NFS_BIND_CODE(0x00644bc0, nfs::init::EventSequencer_System_Update);
NFS_DIAGNOSTIC_CODE(0x00644bc0, nfs::init::EventSequencer_System_Update);
