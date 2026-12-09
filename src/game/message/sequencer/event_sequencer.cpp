#include "game/message/sequencer/event_sequencer.h"
#include "game/message/sequencer/sequencer_timing.h"
#include "game/message/sequencer/registry_storage.h"
#include "core/original_data/location.h"
#include "game/runtime/original_data/objects.h"

#include "core/field.h"
#include "core/hash.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::message {
namespace {

template<auto KeyAddress, auto NameAddress>
unsigned InitializeSequencerActionHash() {
    const unsigned key = Named<decltype(HashString)>(&HashString)(
        reinterpret_cast<const char*>(NameAddress.Address()));
    *reinterpret_cast<volatile unsigned*>(KeyAddress.Address()) = key;
    return key;
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template<class Fn> Fn* Slot(void* object, unsigned offset) {
    unsigned char* table;
    __builtin_memcpy(&table, object, sizeof(table));
    Fn* entry;
    __builtin_memcpy(&entry, table + offset, sizeof(entry));
    return entry;
}

unsigned RegistryIndex(const EventSequencerSystem* system) {
    const unsigned count = RegisteredSequencerCount();
    auto* const registry = RegisteredSequencerSystems();
    for (unsigned index = 0; index < count; ++index) {
        if (registry[index] == system) return index;
    }
    return 0xffffffffu;
}
}

void EventSequencerSystem::Enter(unsigned first, unsigned name) {
    if (definition == nullptr) return;
    if (activeSpan != nullptr) {
        Stop(first, 1, 0);
    }
    SequencerDefinition* const source = definition;
    void* const found = reinterpret_cast<void*>(source->FindState(name));
    state = found;
    if (found != nullptr) {
        stateName = name;
        return;
    }
    state = reinterpret_cast<void*>(source->FindState(source->defaultState));
    stateName = source->defaultState;
}

EventSequencerSystem* EventSequencer::SystemAt(unsigned index) {
    // Keep the original DWORD address arithmetic, including an absent base.
    return reinterpret_cast<EventSequencerSystem*>(
        reinterpret_cast<unsigned>(systemsStorage) + index * 0x40u);
}

void EventSequencer::TerminateAll(unsigned first, unsigned reset, unsigned last) {
    for (unsigned index = 0; index < systemCount; ++index) {
        EventSequencerSystem* const system = SystemAt(index);
        const unsigned registered = RegistryIndex(system);
        system->TerminateAction(
            NFS_OBJ(bss_0092040C), registered, first,
            static_cast<unsigned char>(reset), last);
    }
}

void EventSequencer::Advance(float dt, unsigned value) {
    for (unsigned index = 0; index < systemCount; ++index) {
        EventSequencerSystem* const system = SystemAt(index);
        if (!(system->resumeTime >= NFS_OBJ(sharedFloatZero))) continue;
        const float countdown = system->resumeTime;
        StoreWord(system, offsetof(EventSequencerSystem, resumeTime), 0xbf800000u);
        system->currentTime = ResumedSequencerTime(dt, countdown, system->currentTime);
        system->Publish(NFS_OBJ(bss_00920430), value);
    }
}

void EventSequencerSystem::Terminate() {
    if (owner == nullptr) return;
    const unsigned index = RegistryIndex(this);
    unsigned bound;
    __builtin_memcpy(&bound, &currentTime, sizeof(bound));
    TerminateAction(NFS_OBJ(bss_00920428), index, bound, 1, 0);
    owner = nullptr;
}

unsigned char EventSequencer::Stimulate(unsigned key, void* first, void* second,
                                        void* third, int kind) {
    using FindSystem = void* NFS_THISCALL(void*, unsigned);
    void* const system = Slot<FindSystem>(this, 0x28)(this, key);
    if (system == nullptr) return 0;
    return static_cast<EventSequencerSystem*>(system)->ProcessStimulus(first, second, third, kind);
}

bool EventSequencer::Offer(unsigned first, unsigned second, unsigned third, unsigned fourth) {
    bool taken = false;
    for (unsigned index = 0; index < systemCount; ++index) {
        if (SystemAt(index)->ProcessStimulus(
                reinterpret_cast<void*>(first), reinterpret_cast<void*>(second),
                reinterpret_cast<void*>(third), static_cast<int>(fourth)) != 0) {
            taken = true;
        }
    }
    return taken;
}

bool EventSequencer::Offer(unsigned first, unsigned second, unsigned third) {
    bool taken = false;
    for (unsigned index = 0; index < systemCount; ++index) {
        if (SystemAt(index)->ProcessStimulus(
                reinterpret_cast<void*>(NFS_OBJ(bss_00920458)),
                reinterpret_cast<void*>(first), reinterpret_cast<void*>(second),
                static_cast<int>(third)) != 0) {
            taken = true;
        }
    }
    return taken;
}

void EventSequencerSystem::Terminate(unsigned first, unsigned second, unsigned third) {
    SequencerSpan* const span = activeSpan;
    if (span != nullptr) {
        unsigned from;
        unsigned to;
        __builtin_memcpy(&from, &currentTime, sizeof(from));
        __builtin_memcpy(&to, &span->endTime, sizeof(to));
        FireTimedEncoded(from, to);
    }
    const unsigned index = RegistryIndex(this);
    TerminateAction(NFS_OBJ(bss_00920414), index, first,
        static_cast<unsigned char>(second), third);
}

}  // namespace nfs::message

namespace nfs::init {
void NFS_THISCALL Enter_644280(void* self, unsigned first, unsigned name) {
    static_cast<message::EventSequencerSystem*>(self)->Enter(first, name);
}
void NFS_THISCALL TerminateAll_645440(void* self, unsigned first, unsigned reset, unsigned last) {
    static_cast<message::EventSequencer*>(self)->TerminateAll(first, reset, last);
}
void NFS_THISCALL Advance_645860(void* self, float dt, unsigned value) {
    static_cast<message::EventSequencer*>(self)->Advance(dt, value);
}
void NFS_THISCALL Terminate_645ce0(void* self) {
    static_cast<message::EventSequencerSystem*>(self)->Terminate();
}
unsigned char NFS_THISCALL Stimulate_6467b0(void* self, unsigned key, void* first,
                                          void* second, void* third, int kind) {
    return static_cast<message::EventSequencer*>(self)->Stimulate(key, first, second, third, kind);
}
bool NFS_THISCALL Offer_6467f0(void* self, unsigned first, unsigned second,
                              unsigned third, unsigned fourth) {
    return static_cast<message::EventSequencer*>(self)->Offer(first, second, third, fourth);
}
bool NFS_THISCALL Offer_646850(void* self, unsigned first, unsigned second, unsigned third) {
    return static_cast<message::EventSequencer*>(self)->Offer(first, second, third);
}
void NFS_THISCALL Terminate_6468b0(void* self, unsigned first, unsigned second, unsigned third) {
    static_cast<message::EventSequencerSystem*>(self)->Terminate(first, second, third);
}
}

NFS_BIND_CODE(0x00644280, nfs::init::Enter_644280);
NFS_DIAGNOSTIC_CODE(0x00644280, nfs::init::Enter_644280);
NFS_BIND_CODE(0x00645440, nfs::init::TerminateAll_645440);
NFS_DIAGNOSTIC_CODE(0x00645440, nfs::init::TerminateAll_645440);
NFS_BIND_CODE(0x00645860, nfs::init::Advance_645860);
NFS_DIAGNOSTIC_CODE(0x00645860, nfs::init::Advance_645860);
NFS_BIND_CODE(0x00645ce0, nfs::init::Terminate_645ce0);
NFS_DIAGNOSTIC_CODE(0x00645ce0, nfs::init::Terminate_645ce0);
NFS_BIND_CODE(0x006467b0, nfs::init::Stimulate_6467b0);
NFS_DIAGNOSTIC_CODE(0x006467b0, nfs::init::Stimulate_6467b0);
NFS_BIND_CODE(0x006467f0, nfs::init::Offer_6467f0);
NFS_DIAGNOSTIC_CODE(0x006467f0, nfs::init::Offer_6467f0);
NFS_BIND_CODE(0x00646850, nfs::init::Offer_646850);
NFS_DIAGNOSTIC_CODE(0x00646850, nfs::init::Offer_646850);
NFS_BIND_CODE(0x006468b0, nfs::init::Terminate_6468b0);
NFS_DIAGNOSTIC_CODE(0x006468b0, nfs::init::Terminate_6468b0);

// create
NFS_BIND_CODE(0x008869a0, nfs::message::InitializeSequencerActionHash<NFS_COPY_LOCATION(bss_00920460), NFS_COPY_LOCATION(rdata_008A66F0)>);
NFS_DIAGNOSTIC_CODE(0x008869a0, nfs::message::InitializeSequencerActionHash<NFS_COPY_LOCATION(bss_00920460), NFS_COPY_LOCATION(rdata_008A66F0)>);
// trigger
NFS_BIND_CODE(0x008869c0, nfs::message::InitializeSequencerActionHash<NFS_COPY_LOCATION(bss_00920458), NFS_COPY_LOCATION(rdata_008A66E8)>);
NFS_DIAGNOSTIC_CODE(0x008869c0, nfs::message::InitializeSequencerActionHash<NFS_COPY_LOCATION(bss_00920458), NFS_COPY_LOCATION(rdata_008A66E8)>);
// start
NFS_BIND_CODE(0x008869e0, nfs::message::InitializeSequencerActionHash<NFS_COPY_LOCATION(bss_0092044C), NFS_COPY_LOCATION(rdata_008A66E0)>);
NFS_DIAGNOSTIC_CODE(0x008869e0, nfs::message::InitializeSequencerActionHash<NFS_COPY_LOCATION(bss_0092044C), NFS_COPY_LOCATION(rdata_008A66E0)>);
// end
NFS_BIND_CODE(0x00886a00, nfs::message::InitializeSequencerActionHash<NFS_COPY_LOCATION(bss_00920414), NFS_COPY_LOCATION(rdata_008A66DC)>);
NFS_DIAGNOSTIC_CODE(0x00886a00, nfs::message::InitializeSequencerActionHash<NFS_COPY_LOCATION(bss_00920414), NFS_COPY_LOCATION(rdata_008A66DC)>);
// stop
NFS_BIND_CODE(0x00886a20, nfs::message::InitializeSequencerActionHash<NFS_COPY_LOCATION(bss_0092040C), NFS_COPY_LOCATION(rdata_008A66D4)>);
NFS_DIAGNOSTIC_CODE(0x00886a20, nfs::message::InitializeSequencerActionHash<NFS_COPY_LOCATION(bss_0092040C), NFS_COPY_LOCATION(rdata_008A66D4)>);
// pause
NFS_BIND_CODE(0x00886a40, nfs::message::InitializeSequencerActionHash<NFS_COPY_LOCATION(bss_00920424), NFS_COPY_LOCATION(rdata_008A66CC)>);
NFS_DIAGNOSTIC_CODE(0x00886a40, nfs::message::InitializeSequencerActionHash<NFS_COPY_LOCATION(bss_00920424), NFS_COPY_LOCATION(rdata_008A66CC)>);
// resume
NFS_BIND_CODE(0x00886a60, nfs::message::InitializeSequencerActionHash<NFS_COPY_LOCATION(bss_00920430), NFS_COPY_LOCATION(rdata_008A66C4)>);
NFS_DIAGNOSTIC_CODE(0x00886a60, nfs::message::InitializeSequencerActionHash<NFS_COPY_LOCATION(bss_00920430), NFS_COPY_LOCATION(rdata_008A66C4)>);
// unload
NFS_BIND_CODE(0x00886a80, nfs::message::InitializeSequencerActionHash<NFS_COPY_LOCATION(bss_00920428), NFS_COPY_LOCATION(rdata_008A66BC)>);
NFS_DIAGNOSTIC_CODE(0x00886a80, nfs::message::InitializeSequencerActionHash<NFS_COPY_LOCATION(bss_00920428), NFS_COPY_LOCATION(rdata_008A66BC)>);
// stimulus
NFS_BIND_CODE(0x00886aa0, nfs::message::InitializeSequencerActionHash<NFS_COPY_LOCATION(bss_00920410), NFS_COPY_LOCATION(rdata_008A7F64)>);
NFS_DIAGNOSTIC_CODE(0x00886aa0, nfs::message::InitializeSequencerActionHash<NFS_COPY_LOCATION(bss_00920410), NFS_COPY_LOCATION(rdata_008A7F64)>);
// result
NFS_BIND_CODE(0x00886ac0, nfs::message::InitializeSequencerActionHash<NFS_COPY_LOCATION(bss_00920450), NFS_COPY_LOCATION(rdata_008A7F70)>);
NFS_DIAGNOSTIC_CODE(0x00886ac0, nfs::message::InitializeSequencerActionHash<NFS_COPY_LOCATION(bss_00920450), NFS_COPY_LOCATION(rdata_008A7F70)>);

// These type keys retain their cells in the sequencer archive startup sequence.
// WEAPON
NFS_BIND_CODE(0x00886b40, nfs::message::InitializeSequencerActionHash<NFS_COPY_LOCATION(bss_0092045C), NFS_COPY_LOCATION(rdata_008A7F78)>);
NFS_DIAGNOSTIC_CODE(0x00886b40, nfs::message::InitializeSequencerActionHash<NFS_COPY_LOCATION(bss_0092045C), NFS_COPY_LOCATION(rdata_008A7F78)>);
// GADGET
NFS_BIND_CODE(0x00886b60, nfs::message::InitializeSequencerActionHash<NFS_COPY_LOCATION(bss_00920448), NFS_COPY_LOCATION(rdata_008A7F80)>);
NFS_DIAGNOSTIC_CODE(0x00886b60, nfs::message::InitializeSequencerActionHash<NFS_COPY_LOCATION(bss_00920448), NFS_COPY_LOCATION(rdata_008A7F80)>);
