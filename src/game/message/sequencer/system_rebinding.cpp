#include "game/message/sequencer/event_sequencer.h"

#include "core/hook.h"
#include "game/stl/algorithms/unsigned_word_bounds.h"
#include "game/init/original_data/objects.h"

namespace nfs::message {
namespace {

template <bool BorrowedEqualityKey>
void* ResolveState(SequencerDefinition& definition, unsigned wanted,
                   const volatile unsigned& equalityKey) {
    const volatile SequencerDefinition& live = definition;
    unsigned* const first = &definition.firstKey;
    unsigned* const past = stl::UnsignedWordEnd(first, static_cast<unsigned>(live.stateCount));
    const unsigned* const found = stl::UnsignedWordLowerBound(first, past, wanted);
    if (reinterpret_cast<unsigned>(found) >= reinterpret_cast<unsigned>(past)) return nullptr;
    unsigned candidate = *static_cast<const volatile unsigned*>(found);
    if constexpr (BorrowedEqualityKey) {
        // The selected DWORD is read before the late load of original S8.
        asm volatile("" : "+r"(candidate) : : "memory");
    }
    if (candidate != equalityKey) return nullptr;

    // The value run starts at the fresh count, not the held search boundary.
    const unsigned count = static_cast<unsigned>(live.stateCount);
    const unsigned index = (reinterpret_cast<unsigned>(found) -
                            reinterpret_cast<unsigned>(first)) / 4u;
    const auto* const value = stl::UnsignedWordEnd(first, index + count);
    return reinterpret_cast<void*>(*static_cast<const volatile unsigned*>(value));
}

void ResolveSystemState(volatile EventSequencerSystem& system,
                        const SequencerRebindArguments& incoming) {
    const unsigned wanted = incoming.wanted;
    // TerminateAction can replace this system's definition. Its original
    // pointer is used only for the presence check before termination.
    SequencerDefinition& definition = *system.definition;
    const volatile SequencerDefinition& live = definition;
    void* const resolved = ResolveState<true>(definition, wanted, incoming.wanted);
    system.state = resolved;
    if (resolved != nullptr) {
        system.stateName = incoming.wanted;
        return;
    }
    const unsigned fallback = live.defaultState;
    system.state = ResolveState<false>(definition, fallback, fallback);
    system.stateName = live.defaultState;
}

__attribute__((noipa, force_align_arg_pointer))
unsigned RunRebind(EventSequencer* self, const SequencerRebindArguments* incoming) {
    return self->RebindSystemStates(*incoming);
}

}  // namespace

unsigned EventSequencer::RebindSystemStates(const SequencerRebindArguments& incoming) {
    const volatile EventSequencer& owner = *this;
    unsigned count = owner.systemCount;
    unsigned index = 0;
    for (; index < count; ++index) {
        auto* const system = reinterpret_cast<EventSequencerSystem*>(
            reinterpret_cast<unsigned>(owner.systemsStorage) + index * 0x40u);
        volatile EventSequencerSystem& live = *system;
        if (live.definition != nullptr) {
            if (live.activeSpan != nullptr) {
                const unsigned registered = EventSequencerRegistry::IndexOf(system);
                const unsigned bound = incoming.bound;
                const unsigned request = *reinterpret_cast<const volatile unsigned*>(
                    NFS_AT(bss_0092040C));
                system->TerminateAction(request, registered, bound, 1u, 0u);
            }
            ResolveSystemState(live, incoming);
        }
        count = owner.systemCount;
    }
    return index;
}

// 6455E0 (vtable 8A7EC8, slot 12): ECX self, original S4/S8, full EAX
// processed index, RET 8. Only the two public cells are borrowed.
__attribute__((naked, noipa)) unsigned NFS_THISCALL EventSequencer::RebindSystems(
    EventSequencer*, unsigned, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[run]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $8"
        : : [run] "i"(&RunRebind) : "memory");
}

}  // namespace nfs::message

NFS_BIND_CODE(0x006455e0, nfs::message::EventSequencer::RebindSystems);
NFS_DIAGNOSTIC_CODE(0x006455e0, nfs::message::EventSequencer::RebindSystems);
