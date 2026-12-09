#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/sim/interface_registry.h"

namespace nfs::message {

struct SequencerDefinition {
    unsigned initialState;
    unsigned defaultState;
    int stateCount;
    unsigned firstKey;

    unsigned FindState(unsigned key);
};

struct SequencerSpan {
    unsigned unk_00;
    unsigned eventCount;
    unsigned timedEventCount;
    float endTime;
};

// The 0x40-byte systems stored by EventSequencer.
struct EventSequencerSystem {
    void* owner;
    SequencerDefinition* definition;
    void* state;
    SequencerSpan* activeSpan;
    float rate;
    float progress;
    float currentTime;
    float resumeTime;
    unsigned stateName;
    unsigned nextStateName;
    unsigned queuedStateName;
    unsigned durationBits;
    unsigned pending0;
    unsigned pending1;
    unsigned pending2;
    unsigned pending3;

    void Reset(unsigned rateBits);
    void Unregister();
    SequencerSpan* RearmPending();
    bool UpdateEncoded(unsigned token, unsigned pointBits);
    bool Publish(unsigned wanted, unsigned filterWord);
    void FireTimedEncoded(unsigned fromBits, unsigned toBits);
    bool Start(unsigned first, unsigned pointBits, unsigned last);
    bool TerminateAction(unsigned system, unsigned index, unsigned bound,
                         unsigned char reset, unsigned last);
    void Stop(unsigned bound, unsigned char reset, unsigned last);
    unsigned char ProcessStimulus(void* first, void* second, void* third, int kind);
    void Enter(unsigned first, unsigned name);
    void Terminate();
    void Terminate(unsigned first, unsigned second, unsigned third);
    bool Resume(unsigned timeBits, unsigned value);
    unsigned FinishResume(float elapsed, unsigned value);
};

struct __attribute__((may_alias)) EventClient {
    volatile unsigned table;
    sim::InterfaceRegistry* volatile owner;
    volatile unsigned id;

    // The registry stores this entry's code identity as data.
    static unsigned RegistryIdentity();
    static EventClient* NFS_THISCALL InitializeEntry(
        EventClient* self, sim::InterfaceRegistry* registry);
    static volatile unsigned* NFS_THISCALL PublishId(volatile unsigned* id);

    void Initialize(sim::InterfaceRegistry* registry);
    void Destroy();
};

// Borrowed original formal packets. Callbacks may replace fields before a
// later stage consumes them; the entry adapters never copy these packets.
struct __attribute__((may_alias)) EventSequencerConstruction {
    void* volatile owner;
    volatile unsigned name;
    void* volatile definition;
    volatile unsigned first;
    volatile unsigned rateBits;
};
struct __attribute__((may_alias)) EventSequencerResource {
    unsigned unk_00;
    unsigned packedFlags;
    unsigned unk_08;
    unsigned definitionOffset;
};
struct __attribute__((may_alias)) EventSequencerCreation {
    void* volatile owner;
    volatile unsigned name;
    EventSequencerResource* volatile resource;
    volatile unsigned first;
    volatile unsigned rateBits;
};
struct __attribute__((may_alias)) EventSequencerKeyCreation {
    void* volatile owner;
    volatile unsigned name;
    volatile unsigned key;
    volatile unsigned first;
    volatile unsigned rateBits;
};

// The original three public argument cells remain borrowed across callbacks.
struct __attribute__((may_alias)) SequencerStopArguments {
    volatile unsigned bound;
    volatile unsigned reset;
    volatile unsigned last;
};
static_assert(sizeof(SequencerStopArguments) == 12);
static_assert(offsetof(SequencerStopArguments, reset) == 4);
static_assert(offsetof(SequencerStopArguments, last) == 8);

struct __attribute__((may_alias)) SequencerRebindArguments {
    volatile unsigned bound;
    volatile unsigned wanted;
};
static_assert(sizeof(SequencerRebindArguments) == 8);
static_assert(offsetof(SequencerRebindArguments, wanted) == 4);

struct __attribute__((may_alias)) EventSequencer {
    EventClient client;
    sim::InterfaceRegistry interfaces;
    void* definition;
    unsigned name;
    unsigned char* systemsStorage;
    unsigned systemCount;
    unsigned char publishFlag;

    void Initialize(EventSequencerConstruction& incoming);
    void Destroy();
    static EventSequencer* NFS_THISCALL Delete(EventSequencer*, unsigned)
        __attribute__((naked, noipa));
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        DetachDefinition(EventSequencer* self);
    void __attribute__((noipa)) StopAndFlush(const volatile SequencerStopArguments& incoming);
    static void NFS_THISCALL StopAndFlushEntry(
        EventSequencer* self, unsigned bound, unsigned reset, unsigned last);
    unsigned RebindSystemStates(const SequencerRebindArguments& incoming);
    static unsigned NFS_THISCALL RebindSystems(
        EventSequencer* self, unsigned bound, unsigned wanted);
    static EventSequencer* Create(EventSequencerCreation& incoming);
    static EventSequencer* CreateByKey(EventSequencerKeyCreation& incoming);

    EventSequencerSystem* SystemAt(unsigned index);
    void* DefinitionAt(unsigned index) const;
    EventSequencerSystem* CheckedSystemAt(unsigned index) const;
    bool HasActiveSystems() const;
    void Relocate(unsigned delta);
    void Rewind();
    bool Publish(unsigned wanted, unsigned value);
    void Resume(unsigned timeBits, unsigned value);
    void TerminateAll(unsigned first, unsigned reset, unsigned last);
    void Advance(float dt, unsigned value);
    unsigned char Stimulate(unsigned key, void* first, void* second,
                           void* third, int kind);
    bool Offer(unsigned first, unsigned second, unsigned third, unsigned fourth);
    bool Offer(unsigned first, unsigned second, unsigned third);
};

class EventSequencerRegistry {
public:
    static unsigned SetClockBits(unsigned timeBits);
    static void Update(float time);
    static void Advance(float delta);
    static void AdvanceEncoded(unsigned deltaBits);
    static bool RemoveAt(unsigned index);
    static unsigned IndexOf(const EventSequencerSystem* system);
    static void StopAll(unsigned bound);
};

static_assert(sizeof(SequencerDefinition) == 0x10);
static_assert(sizeof(SequencerSpan) == 0x10);
static_assert(offsetof(SequencerSpan, eventCount) == 4);
static_assert(offsetof(SequencerSpan, timedEventCount) == 8);
static_assert(offsetof(SequencerSpan, endTime) == 0xc);
static_assert(offsetof(SequencerDefinition, stateCount) == 8);
static_assert(offsetof(SequencerDefinition, firstKey) == 0xc);
static_assert(sizeof(EventSequencerSystem) == 0x40);
static_assert(offsetof(EventSequencerSystem, definition) == 4);
static_assert(offsetof(EventSequencerSystem, state) == 8);
static_assert(offsetof(EventSequencerSystem, activeSpan) == 0xc);
static_assert(offsetof(EventSequencerSystem, rate) == 0x10);
static_assert(offsetof(EventSequencerSystem, progress) == 0x14);
static_assert(offsetof(EventSequencerSystem, currentTime) == 0x18);
static_assert(offsetof(EventSequencerSystem, resumeTime) == 0x1c);
static_assert(offsetof(EventSequencerSystem, stateName) == 0x20);
static_assert(offsetof(EventSequencerSystem, nextStateName) == 0x24);
static_assert(offsetof(EventSequencerSystem, queuedStateName) == 0x28);
static_assert(offsetof(EventSequencerSystem, pending0) == 0x30);
static_assert(offsetof(EventSequencerSystem, pending3) == 0x3c);
static_assert(sizeof(EventClient) == 12);
static_assert(offsetof(EventClient, owner) == 4);
static_assert(offsetof(EventClient, id) == 8);
static_assert(sizeof(EventSequencerConstruction) == 20);
static_assert(sizeof(EventSequencerCreation) == 20);
static_assert(sizeof(EventSequencerKeyCreation) == 20);
static_assert(sizeof(EventSequencer) == 0x30);
static_assert(offsetof(EventSequencer, interfaces) == 0xc);
static_assert(offsetof(EventSequencer, definition) == 0x1c);
static_assert(offsetof(EventSequencer, name) == 0x20);
static_assert(offsetof(EventSequencer, systemsStorage) == 0x24);
static_assert(offsetof(EventSequencer, systemCount) == 0x28);
static_assert(offsetof(EventSequencer, publishFlag) == 0x2c);

}  // namespace nfs::message

namespace nfs::init {
// Physical legacy entries keep existing named consumers and return contracts.
void* NFS_THISCALL Construct_6451a0(void*, void*, unsigned, void*, unsigned, unsigned);
void NFS_THISCALL Destroy_645540(void*);
void* Make_645940(void*, unsigned, void*, unsigned, unsigned);
void* MakeByKey_6459e0(void*, unsigned, unsigned, unsigned, unsigned);
} // namespace nfs::init
