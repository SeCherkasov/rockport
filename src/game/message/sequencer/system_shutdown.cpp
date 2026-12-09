#include "game/message/sequencer/event_sequencer.h"
#include "game/message/sequencer/registry_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstdint>

namespace nfs::message {
namespace {
struct __attribute__((may_alias)) SequencerWord { unsigned value; };
static_assert(sizeof(std::uintptr_t) == 4);

unsigned ReadWord(const void* address) {
    return static_cast<const volatile SequencerWord*>(address)->value;
}
EventSequencerSystem* CurrentSystem(volatile EventSequencer& owner,
                                    unsigned offset) {
    return reinterpret_cast<EventSequencerSystem*>(
        reinterpret_cast<std::uintptr_t>(owner.systemsStorage) + offset);
}

__attribute__((noipa, force_align_arg_pointer))
void RunStopAndFlush(EventSequencer* self,
                     const volatile SequencerStopArguments* incoming) {
    self->StopAndFlush(*incoming);
}
}  // namespace

unsigned EventSequencerRegistry::IndexOf(const EventSequencerSystem* system) {
    const unsigned count = static_cast<const volatile unsigned&>(RegisteredSequencerCount());
    EventSequencerSystem* const volatile* const registry = RegisteredSequencerSystems();
    for (unsigned index = 0; index < count; ++index) {
        if (registry[index] == system) return index;
    }
    return 0xffffffffu;
}

void NFS_THISCALL EventSequencer::DetachDefinition(EventSequencer* self) {
    volatile EventSequencer& owner = *self;
    if (owner.definition == nullptr) return;
    unsigned count = owner.systemCount;
    owner.definition = nullptr;
    unsigned offset = 0;
    for (unsigned index = 0; index < count; ++index, offset += 0x40u) {
        EventSequencerSystem* const system = CurrentSystem(owner, offset);
        // The established system operation checks owner, terminates its action,
        // and clears that same held system after callbacks return.
        system->Terminate();
        count = owner.systemCount;
    }
}

void EventSequencer::StopAndFlush(
    const volatile SequencerStopArguments& incoming) {
    volatile EventSequencer& owner = *this;
    unsigned count = owner.systemCount;
    unsigned offset = 0;
    for (unsigned index = 0; index < count; ++index, offset += 0x40u) {
        EventSequencerSystem* const system = CurrentSystem(owner, offset);
        const volatile EventSequencerSystem& state = *system;
        SequencerSpan* const span = state.activeSpan;
        if (span != nullptr) {
            const unsigned until = ReadWord(&span->endTime);
            const unsigned from = ReadWord(&system->currentTime);
            system->FireTimedEncoded(from, until);
        }
        const unsigned registered = EventSequencerRegistry::IndexOf(system);
        // These are the caller's actual words, read after delivery and lookup.
        const unsigned last = incoming.last;
        const unsigned reset = incoming.reset;
        const unsigned bound = incoming.bound;
        const unsigned request = ReadWord(reinterpret_cast<void*>(NFS_AT(bss_00920414)));
        system->TerminateAction(request, registered, bound,
                                static_cast<unsigned char>(reset), last);
        count = owner.systemCount;
    }
}

__attribute__((naked, noipa)) void NFS_THISCALL EventSequencer::StopAndFlushEntry(
    EventSequencer*, unsigned, unsigned, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[run]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $12"
        : : [run] "i"(&RunStopAndFlush) : "memory");
}
}  // namespace nfs::message

NFS_BIND_CODE(0x00646730, nfs::message::EventSequencer::DetachDefinition);
NFS_DIAGNOSTIC_CODE(0x00646730, nfs::message::EventSequencer::DetachDefinition);
NFS_BIND_CODE(0x006471b0, nfs::message::EventSequencer::StopAndFlushEntry);
NFS_DIAGNOSTIC_CODE(0x006471b0, nfs::message::EventSequencer::StopAndFlushEntry);
