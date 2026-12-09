#include "game/sim/schedule.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "core/field.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "game/message/events/event_callback_tables.h"
#include "game/message/events/event_key_tree.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/init/original_data/objects.h"
#include <cstdint>
#include <new>

namespace nfs::sim {

void Schedule::Destroy() {
    // 646a90 reloads listCount after each child release. Slots stay untouched.
    vtable = NFS_AT(rdata_008A7F30);
    for (int index = 0; index < listCount; ++index) {
        ScheduleList* list;
        __builtin_memcpy(&list, reinterpret_cast<const unsigned char*>(this) +
            8u + static_cast<unsigned>(index) * 4u, sizeof(list));
        if (list == nullptr) continue;
        list->ClearForDestroy();
        list->ReleaseSentinel();
        memory::FastMemFree(memory::kFastMem, list, sizeof(ScheduleList), nullptr);
    }
}

template <unsigned Identity>
Schedule* NFS_THISCALL Schedule::DeleteStorage(Schedule* self, unsigned flags) {
    self->Destroy();
    const auto lowFlags = *reinterpret_cast<const volatile unsigned char*>(&flags);
    if ((lowFlags & 1u) != 0 && self != nullptr) {
        memory::FastMem::Global().Free(self, sizeof(Schedule), nullptr);
    }
    return self;
}

void Schedule::ResetLists() {
    for (ScheduleList*& slot : lists) {
        ScheduleList* const list = slot;
        if (list != nullptr) {
            list->ClearForReset();
            list->ReleaseSentinel();
            memory::FastMemFree(memory::kFastMem, list, sizeof(ScheduleList), nullptr);
        }
        struct Replacement {
            ScheduleList** slot;
            ScheduleList* volatile head = nullptr;
            volatile bool cleanup = false;
        } replacement{&slot};
        // 645e72 arms raw-head cleanup; 645e94 disarms after publication.
        // Funclet 879d30 frees only this allocation, not completed lists.
        platform::RunWithRuntimeCleanup(
            [](void* payload) {
                auto& state = *static_cast<Replacement*>(payload);
                void* const storage = memory::FastMemAlloc(
                    memory::kFastMem, sizeof(ScheduleList), nullptr);
                state.head = static_cast<ScheduleList*>(storage);
                state.cleanup = true;
                if (storage != nullptr) {
                    auto* const head = ::new (storage) ScheduleList;
                    head->Initialize();
                }
                *state.slot = state.head;
                state.cleanup = false;
            },
            [](void* payload) {
                auto& state = *static_cast<Replacement*>(payload);
                if (state.cleanup && state.head != nullptr) {
                    state.cleanup = false;
                    memory::FastMemFree(memory::kFastMem, state.head,
                                        sizeof(ScheduleList), nullptr);
                }
            }, &replacement);
    }
}

namespace {
// The installed dispatch tables expose only their common cdecl word ABI.
// Individual handler implementations remain outside this request lifecycle.
struct ScheduleHandlers {
    using Callback = void(unsigned);

    static Callback* Resolve(unsigned identifier) {
        const unsigned slot = message::event_keys::FindSlot(identifier);
        if (slot != message::event_keys::NotFound) {
            return reinterpret_cast<Callback*>(
                message::event_callbacks::eventRecorderCallbacks.slots[slot]);
        }
        // Native dispatch deliberately calls null when no key is installed.
        return Opaque<Callback*>(nullptr);
    }
};
}

bool ScheduleNode::ReadyForPhase(const volatile unsigned short& currentPhase) {
    auto* const fields = static_cast<volatile ScheduleNode*>(this);
    const unsigned short requestedPhase = fields->phase;
    if (requestedPhase != currentPhase) return false;
    const unsigned short remaining = fields->delay;
    if (remaining == 0) return true;
    fields->delay = static_cast<unsigned short>(remaining - 1u);
    return false;
}

void ScheduleNode::Dispatch() {
    const auto* const fields = static_cast<const volatile ScheduleNode*>(this);
    ScheduleHandlers::Callback* const handler = ScheduleHandlers::Resolve(fields->handlerId);
    const unsigned argument = fields->argument;
    handler(argument);
}

ScheduleNode* ScheduleNode::AdvanceAfterDispatch(Schedule& owner) {
    auto* const fields = static_cast<volatile ScheduleNode*>(this);
    const unsigned short repeat = fields->repeats;
    if (repeat != 0) {
        const unsigned short left = static_cast<unsigned short>(repeat - 1u);
        fields->repeats = left;
        if (left == 0) {
            void* const token = fields->task;
            ScheduleNode* const next = fields->next;
            owner.RemoveTask(token);
            return next;
        }
    }
    return fields->next;
}

bool Schedule::RemoveTask(void* task) {
    auto* const fields = static_cast<volatile Schedule*>(this);
    for (unsigned index = 0; index < 8; ++index) {
        ScheduleNode* const sentinel = static_cast<volatile ScheduleList*>(
            fields->lists[index])->sentinel;
        ScheduleNode* node = static_cast<volatile ScheduleNode*>(sentinel)->next;
        for (; node != sentinel; node = static_cast<volatile ScheduleNode*>(node)->next) {
            if (static_cast<volatile ScheduleNode*>(node)->task != task) continue;
            // Native reloads the selected queue for the accepted erase primitive.
            ScheduleList* const list = fields->lists[index];
            list->Erase(node);
            return true;
        }
    }
    return false;
}

void Schedule::RunPhase(unsigned index, unsigned phase) {
    const unsigned short selectedPhase = static_cast<unsigned short>(phase);
    RunPhaseArgument(index, selectedPhase);
}

void Schedule::RunPhaseArgument(unsigned index, const volatile unsigned short& phase) {
    auto* const fields = static_cast<volatile Schedule*>(this);
    ScheduleNode* const initialSentinel = static_cast<volatile ScheduleList*>(
        fields->lists[index])->sentinel;
    ScheduleNode* node = static_cast<volatile ScheduleNode*>(initialSentinel)->next;
    if (node == initialSentinel) return;
    do {
        if (node->ReadyForPhase(phase)) {
            node->Dispatch();
            node = node->AdvanceAfterDispatch(*this);
        } else {
            node = static_cast<volatile ScheduleNode*>(node)->next;
        }
        // The handler/removal may replace the list or sentinel for this index.
    } while (node != static_cast<volatile ScheduleList*>(fields->lists[index])->sentinel);
}

ScheduleList* Schedule::LeastOccupiedQueue() const {
    const auto* const fields = static_cast<const volatile Schedule*>(this);
    int best = -1;
    unsigned least = 0xf423f;
    const int count = fields->listCount;
    for (int index = 0; index < count; ++index) {
        // Native walks listCount words, including words beyond the declared
        // eight-slot view. Integer addressing keeps that contract free of UB.
        const volatile ScheduleList* const child =
            *reinterpret_cast<ScheduleList* const volatile*>(
                reinterpret_cast<std::uintptr_t>(this) + 8u +
                static_cast<unsigned>(index) * 4u);
        const unsigned size = child->size;
        if (size < least) {
            least = size;
            best = index;
        }
    }
    // Native -1 indexes the count word as a pointer when no queue wins.
    // Keep its integer-address calculation rather than invent a fallback queue.
    return *reinterpret_cast<ScheduleList* const volatile*>(
        reinterpret_cast<std::uintptr_t>(this) + 8u + static_cast<unsigned>(best) * 4u);
}

unsigned Schedule::PublishRequest(ScheduleList& queue, ScheduleNode* where,
                                  const ScheduleRequest& request) {
    queue.InsertBefore(where, &request);
    // Allocation/growth may change the serial: native publishes the fresh word.
    auto* const fields = static_cast<volatile Schedule*>(this);
    const unsigned served = fields->nextSerial;
    fields->nextSerial = served + 1u;
    return served;
}

unsigned Schedule::HandToLeast(unsigned handlerId, unsigned argument,
                               unsigned char phase, unsigned short delay,
                               unsigned short repeats) {
    ScheduleList* const chosen = LeastOccupiedQueue();
    ScheduleNode* const holder = static_cast<volatile ScheduleList*>(chosen)->sentinel;
    ScheduleRequest request;
    request.handlerId = handlerId;
    request.argument = argument;
    request.phase = phase;
    request.delay = delay;
    request.repeats = repeats;
    request.serial = static_cast<volatile Schedule*>(this)->nextSerial;
    return PublishRequest(*chosen, holder, request);
}

bool NFS_THISCALL RemoveTask_642f60(void* self, void* task) {
    return static_cast<Schedule*>(self)->RemoveTask(task);
}
struct SchedulePhaseEntry {
    __attribute__((noipa)) static void Invoke(
        Schedule* owner, unsigned index, const volatile unsigned short& phase) {
        owner->RunPhaseArgument(index, phase);
    }
};
// Phase is compared again after callbacks, using the original incoming cell.
__attribute__((naked)) void NFS_THISCALL RunPhase_642fd0(
    [[maybe_unused]] void* self, [[maybe_unused]] unsigned index,
    [[maybe_unused]] unsigned phase) {
    asm volatile("lea 8(%%esp),%%eax\n\t"
                 "push %%eax\n\tpush 8(%%esp)\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 12(%%esp),%%esp\n\tret $8"
                 : : "i"(&SchedulePhaseEntry::Invoke));
    __builtin_unreachable();
}
// Both table entries replace the first argument in its original stack cell.
template <unsigned Identity>
__attribute__((naked, noipa, no_icf)) void NFS_THISCALL RunFirstQueue(
    Schedule*, unsigned, unsigned) {
    asm volatile("movl $0,4(%%esp)\n\tjmp %P0" : : "i"(&RunPhase_642fd0) : "memory");
    __builtin_unreachable();
}
}  // namespace nfs::sim

namespace nfs::dead {
void NFS_THISCALL Reset_645dd0(void* self) {
    static_cast<sim::Schedule*>(self)->ResetLists();
}
}
namespace nfs::message {
unsigned NFS_THISCALL HandToLeast_647dd0(void* self, unsigned first, unsigned second,
                                       unsigned char flag, unsigned,
                                       unsigned short low, unsigned short high) {
    return static_cast<sim::Schedule*>(self)->HandToLeast(first, second, flag, low, high);
}
}
namespace nfs::init {
__attribute__((naked)) void NFS_THISCALL RunLow_6430b0(
    [[maybe_unused]] void* self, [[maybe_unused]] unsigned index,
    [[maybe_unused]] unsigned phase) {
    asm volatile("mov 4(%%esp),%%edx\n\tand $1,%%edx\n\t"
                 "mov %%edx,4(%%esp)\n\tjmp %P0" : : "i"(&sim::RunPhase_642fd0));
    __builtin_unreachable();
}
__attribute__((naked)) void NFS_THISCALL RunLow_6430c0(
    [[maybe_unused]] void* self, [[maybe_unused]] unsigned index,
    [[maybe_unused]] unsigned phase) {
    asm volatile("mov 4(%%esp),%%edx\n\tand $3,%%edx\n\t"
                 "mov %%edx,4(%%esp)\n\tjmp %P0" : : "i"(&sim::RunPhase_642fd0));
    __builtin_unreachable();
}
}

NFS_BIND_CODE(0x00642f60, nfs::sim::RemoveTask_642f60);
NFS_DIAGNOSTIC_CODE(0x00642f60, nfs::sim::RemoveTask_642f60);
NFS_BIND_CODE(0x00642fd0, nfs::sim::RunPhase_642fd0);
NFS_DIAGNOSTIC_CODE(0x00642fd0, nfs::sim::RunPhase_642fd0);
NFS_BIND_CODE(0x00645dd0, nfs::dead::Reset_645dd0);
NFS_DIAGNOSTIC_CODE(0x00645dd0, nfs::dead::Reset_645dd0);
NFS_BIND_CODE(0x00647dd0, nfs::message::HandToLeast_647dd0);
NFS_DIAGNOSTIC_CODE(0x00647dd0, nfs::message::HandToLeast_647dd0);
NFS_BIND_CODE(0x00643090, nfs::sim::RunFirstQueue<0>);
NFS_DIAGNOSTIC_CODE(0x00643090, nfs::sim::RunFirstQueue<0>);
NFS_BIND_CODE(0x006430a0, nfs::sim::RunFirstQueue<1>);
NFS_DIAGNOSTIC_CODE(0x006430a0, nfs::sim::RunFirstQueue<1>);
NFS_BIND_CODE(0x006430b0, nfs::init::RunLow_6430b0);
NFS_DIAGNOSTIC_CODE(0x006430b0, nfs::init::RunLow_6430b0);
NFS_BIND_CODE(0x006430c0, nfs::init::RunLow_6430c0);
NFS_DIAGNOSTIC_CODE(0x006430c0, nfs::init::RunLow_6430c0);

NFS_BIND_CODE(0x00647450, nfs::sim::Schedule::DeleteStorage<0x00647450>);
NFS_DIAGNOSTIC_CODE(0x00647450, nfs::sim::Schedule::DeleteStorage<0x00647450>);
NFS_BIND_CODE(0x006478d0, nfs::sim::Schedule::DeleteStorage<0x006478d0>);
NFS_DIAGNOSTIC_CODE(0x006478d0, nfs::sim::Schedule::DeleteStorage<0x006478d0>);
NFS_BIND_CODE(0x00647910, nfs::sim::Schedule::DeleteStorage<0x00647910>);
NFS_DIAGNOSTIC_CODE(0x00647910, nfs::sim::Schedule::DeleteStorage<0x00647910>);
NFS_BIND_CODE(0x00647950, nfs::sim::Schedule::DeleteStorage<0x00647950>);
NFS_DIAGNOSTIC_CODE(0x00647950, nfs::sim::Schedule::DeleteStorage<0x00647950>);
NFS_BIND_CODE(0x00647990, nfs::sim::Schedule::DeleteStorage<0x00647990>);
NFS_DIAGNOSTIC_CODE(0x00647990, nfs::sim::Schedule::DeleteStorage<0x00647990>);
