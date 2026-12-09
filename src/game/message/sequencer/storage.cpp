#include "game/message/sequencer/event_sequencer.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::message {
namespace {
template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template<class T>
void RelocatePointer(T*& pointer, unsigned delta) {
    const unsigned address = reinterpret_cast<unsigned>(pointer);
    if (address != 0) {
        StoreWord(&pointer, 0, address + delta);
    }
}

// Rewind transports the duration through x87, unlike RearmPending's raw copy.
unsigned SpanDuration(const float* source) {
    unsigned result;
    asm volatile("flds %1\n\tfstps %0" : "=m"(result) : "m"(*source) : "st");
    return result;
}
}  // namespace

void* EventSequencer::DefinitionAt(unsigned index) const {
    const void* const source = definition;
    if (source == nullptr || index >= systemCount) return nullptr;
    return reinterpret_cast<void* const*>(static_cast<const char*>(source) + 8)[index];
}

EventSequencerSystem* EventSequencer::CheckedSystemAt(unsigned index) const {
    if (index >= systemCount) return nullptr;
    return reinterpret_cast<EventSequencerSystem*>(
        reinterpret_cast<unsigned>(systemsStorage) + index * sizeof(EventSequencerSystem));
}

bool EventSequencer::HasActiveSystems() const {
    const unsigned count = systemCount;
    for (unsigned index = 0; index < count; ++index) {
        auto* const systems = Opaque(reinterpret_cast<EventSequencerSystem*>(systemsStorage));
        if (systems[index].activeSpan != nullptr) return true;
    }
    return false;
}

void EventSequencer::Relocate(unsigned delta) {
    RelocatePointer(definition, delta);
    for (unsigned index = 0; index < Opaque(this)->systemCount; ++index) {
        auto* const system = Opaque(this)->SystemAt(index);
        // An absent definition skips all three pointers in this system.
        if (system->definition == nullptr) continue;
        RelocatePointer(system->definition, delta);
        RelocatePointer(system->state, delta);
        RelocatePointer(system->activeSpan, delta);
    }
}

void EventSequencer::Rewind() {
    for (unsigned index = 0; index < Opaque(this)->systemCount; ++index) {
        auto* const system = Opaque(this)->SystemAt(index);
        system->pending0 = 0;
        system->pending1 = 0;
        system->pending2 = 0;
        system->pending3 = 0;
        system->queuedStateName = system->nextStateName;
        const SequencerSpan* const span = Opaque(system)->activeSpan;
        const float* const duration = span != nullptr ? &span->endTime : &NFS_OBJ(sharedFloatZero);
        StoreWord(system, offsetof(EventSequencerSystem, durationBits), SpanDuration(duration));
    }
}

unsigned NFS_THISCALL EventSequencerNameEntry(const EventSequencer* self) {
    static_assert(offsetof(EventSequencer, name) == 0x20);
    return self->name;
}

unsigned NFS_THISCALL SetEventSequencerName(EventSequencer* self, unsigned name) {
    self->name = name;
    return name;
}

unsigned NFS_THISCALL EventSequencerSystemCountEntry(const EventSequencer* self) {
    static_assert(offsetof(EventSequencer, systemCount) == 0x28);
    return self->systemCount;
}

// The init table consumes one stack word and retains the input byte in AL.
__attribute__((naked, noipa))
void NFS_THISCALL SetEventSequencerPublishFlag(EventSequencer*, unsigned char) {
    asm volatile("movb 4(%%esp), %%al\n\tmovb %%al, %c0(%%ecx)\n\tret $4"
                 :: "i"(offsetof(EventSequencer, publishFlag)) : "eax", "memory");
}
}  // namespace nfs::message

namespace nfs::init {
void* NFS_THISCALL EntryAt_645310(const void* self, unsigned index) {
    return static_cast<const message::EventSequencer*>(self)->DefinitionAt(index);
}
void* NFS_THISCALL RecordAt_645330(const void* self, unsigned index) {
    return static_cast<const message::EventSequencer*>(self)->CheckedSystemAt(index);
}
bool NFS_THISCALL AnyEntryHeld(void* self) {
    return static_cast<message::EventSequencer*>(self)->HasActiveSystems();
}
}  // namespace nfs::init

namespace nfs::sweep01 {
void NFS_THISCALL Relocate_645360(void* self, unsigned delta) {
    static_cast<message::EventSequencer*>(self)->Relocate(delta);
}
void NFS_THISCALL Rewind_6453f0(void* self) {
    static_cast<message::EventSequencer*>(self)->Rewind();
}
}  // namespace nfs::sweep01

NFS_BIND_CODE(0x00645310, nfs::init::EntryAt_645310);
NFS_DIAGNOSTIC_CODE(0x00645310, nfs::init::EntryAt_645310);
NFS_BIND_CODE(0x00645330, nfs::init::RecordAt_645330);
NFS_DIAGNOSTIC_CODE(0x00645330, nfs::init::RecordAt_645330);
NFS_BIND_CODE(0x006453c0, nfs::init::AnyEntryHeld);
NFS_DIAGNOSTIC_CODE(0x006453c0, nfs::init::AnyEntryHeld);
NFS_BIND_CODE(0x00645360, nfs::sweep01::Relocate_645360);
NFS_DIAGNOSTIC_CODE(0x00645360, nfs::sweep01::Relocate_645360);
NFS_BIND_CODE(0x006453f0, nfs::sweep01::Rewind_6453f0);
NFS_DIAGNOSTIC_CODE(0x006453f0, nfs::sweep01::Rewind_6453f0);

NFS_BIND_CODE(0x006452e0, nfs::message::EventSequencerNameEntry);
NFS_DIAGNOSTIC_CODE(0x006452e0, nfs::message::EventSequencerNameEntry);
NFS_BIND_CODE(0x006452f0, nfs::message::SetEventSequencerName);
NFS_DIAGNOSTIC_CODE(0x006452f0, nfs::message::SetEventSequencerName);
NFS_BIND_CODE(0x00645300, nfs::message::EventSequencerSystemCountEntry);
NFS_DIAGNOSTIC_CODE(0x00645300, nfs::message::EventSequencerSystemCountEntry);
NFS_BIND_CODE(0x00645350, nfs::message::SetEventSequencerPublishFlag);
NFS_DIAGNOSTIC_CODE(0x00645350, nfs::message::SetEventSequencerPublishFlag);
