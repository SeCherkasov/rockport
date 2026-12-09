#include "core/original_data/shared/text_tokens.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/frontend/settings/controller_action_map.h"
#include "game/race/status/race_publication.h"
#include "core/hook.h"
#include "game/frontend/widgets/feng_hud.h"
#include "game/message/queues/actionqueue.h"
#include "game/race/parameters/race_parameters.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory { void* BumpAllocate(unsigned); }
namespace nfs::message { void* NFS_THISCALL Construct_625ad0(void*); }
namespace nfs::race { unsigned NFS_THISCALL Pending_735620(void*); }

namespace nfs::frontend {
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const void* p, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(p)) + offset);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    void* const table = At<Pointer>(object, 0);
    return reinterpret_cast<Fn*>(At<Word>(table, offset));
}
void* GlobalPointer(unsigned address) { return At<Pointer>(reinterpret_cast<void*>(address), 0); }
using Ask = void* NFS_THISCALL(void*);
using Flag = bool NFS_THISCALL(void*);
using Port = int NFS_THISCALL(void*);
using Find = bool NFS_THISCALL(void*, void**);
using State = int NFS_THISCALL(void*);
using NamedFlag = bool NFS_THISCALL(void*, const char*);
using Enter = void NFS_THISCALL(void*);
using Tell = void NFS_THISCALL(void*, unsigned);
}

struct FEngHud::InputWork {
    FEngHud* self;
    volatile unsigned* incoming;
    void* player;
    message::ActionQueue* queue;
    void* volatile scratch;
    void** ScratchAddress() { return const_cast<void**>(&scratch); }
    volatile int stage;
};

// All six native records have predecessor -1. Pause uses the shared local;
// the other five records reread the actual original S4 on unwind.
void FEngHud::ReleaseInputEvent(void* payload) {
    auto& work = *static_cast<InputWork*>(payload);
    const int stage = work.stage;
    if (stage < 0) return;
    work.stage = -1;
    constexpr unsigned sizes[] = {0x14, 0x10, 0x10, 8, 0xc, 0xc};
    void* const block = stage == 0 ? work.scratch : reinterpret_cast<void*>(work.incoming[0]);
    CodeAt<void(void*, unsigned)>(0x00627420u)(block, sizes[stage]);
}

bool FEngHud::ConfigureInput(InputWork& work, void* player) {
    if (player == nullptr || Slot<Ask>(player, 0x14)(player) == nullptr) {
        work.queue->SetPort(-1);
        work.queue->SetConfig(0, reinterpret_cast<const void*>(NFS_AT(rdata_008A0EC4)));
        return false;
    }
    bool wheel = false;
    if (Slot<Ask>(player, 0x3c)(player) != nullptr) {
        void* const controller = Slot<Ask>(player, 0x3c)(player);
        wheel = Slot<Flag>(controller, 0xc)(controller);
    }
    // Native holds the table before S4 changes, then reads its slot after.
    void* const portTable = At<Pointer>(player, 0);
    work.incoming[0] = reinterpret_cast<unsigned>(work.queue);
    const int port = reinterpret_cast<Port*>(At<Word>(portTable, 0x34))(player);
    work.queue->SetPort(port);
    void* const settings = Slot<Ask>(player, 0x14)(player);
    bool alternate = At<unsigned char>(settings, 7) != 0;
    unsigned index = At<Word>(settings, 8);
    if (wheel) { index = 0; alternate = true; }
    const unsigned config = ControllerActionMapHash(
        ControllerActionContext::Frontend, index, alternate);
    work.queue->SetConfig(config, reinterpret_cast<const void*>(NFS_AT(rdata_008A0EC4)));
    return true;
}

void FEngHud::RouteResultsInput(InputWork& work, void* player) {
    if (static_cast<unsigned char>(race::Pending_735620(
            reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)))) != 0) return;
    void* const database = GlobalPointer(NFS_AT(bss_0091CF90));
    const unsigned flags = At<Word>(database, 0x12c);
    if ((flags & ((1u << 6) | (1u << 3))) != 0) return;
    void* const simable = Slot<Ask>(player, 4)(player);
    if (CodeAt<Find>(0x0040e020u)(simable, work.ScratchAddress())) {
        void* const found = work.scratch;
        void* const vehicle = Slot<Ask>(found, 0xa0)(found);
        if (vehicle != nullptr && Slot<State>(vehicle, 0x114)(vehicle) == 2 &&
            FindInterface(CodeAddress(0x005659c0u), work.ScratchAddress())) {
            void* const trigger = work.scratch;
            if (Slot<Flag>(trigger, 8)(trigger) &&
                Slot<NamedFlag>(trigger, 0xc)(trigger,
                    reinterpret_cast<const char*>(NFS_AT(safehouseLocationToken)))) {
                Slot<Enter>(vehicle, 0x130)(vehicle);
                work.queue = reinterpret_cast<message::ActionQueue*>(work.incoming[0]);
                return;
            }
            // EDI held the trigger across its callbacks; native reloads S4.
            work.queue = reinterpret_cast<message::ActionQueue*>(work.incoming[0]);
        }
    }
    void* const world = GlobalPointer(::nfs::race::PublishedRaceStatus::Address());
    if (At<Word>(world, 0x1960) == 1 &&
        static_cast<unsigned char>(reinterpret_cast<const race::RaceParameters*>(
            At<Pointer>(world, 0x1968))->ReadFlag(0x2b1f54f6u, 7u)) == 0) {
        void* const event = memory::BumpAllocate(0x10);
        work.incoming[0] = reinterpret_cast<unsigned>(event);
        work.stage = 1;
        if (event != nullptr) CodeAt<void NFS_THISCALL(void*, int, int)>(0x00642140u)(event, 0, 1);
        work.stage = -1;
    } else if (static_cast<volatile FEngHud*>(this)->stateByte != 0) {
        void* const event = memory::BumpAllocate(0x10);
        work.incoming[0] = reinterpret_cast<unsigned>(event);
        work.stage = 2;
        if (event != nullptr) CodeAt<void NFS_THISCALL(void*, int, int)>(0x00642140u)(event, 1, 1);
        work.stage = -1;
    } else if (FindInterface(CodeAddress(0x005659c0u), work.ScratchAddress())) {
        void* const trigger = work.scratch;
        if (Slot<Flag>(trigger, 8)(trigger)) {
            const unsigned first = At<Word>(this, 0x298);
            Slot<Tell>(trigger, 0x20)(trigger, first);
            const unsigned second = At<Word>(this, 0x298);
            Slot<Tell>(trigger, 0x24)(trigger, second);
        }
    }
}

void FEngHud::DispatchInput(InputWork& work, unsigned action, void* player) {
    switch (action) {
    case 0x2d: {
        void* const event = memory::BumpAllocate(0x14);
        work.scratch = event;
        work.stage = 0;
        if (event != nullptr) {
            void* const subject = Slot<Ask>(player, 0x1c)(player);
            CodeAt<void NFS_THISCALL(void*, void*, int, int)>(0x00623a90u)(event, subject, 0, 0);
        }
        work.queue = reinterpret_cast<message::ActionQueue*>(work.incoming[0]);
        work.stage = -1;
        break;
    }
    case 0x2e: RouteResultsInput(work, player); break;
    case 0x2f: {
        void* const world = GlobalPointer(::nfs::race::PublishedRaceStatus::Address());
        if (At<Word>(world, 0x1960) != 0) break;
        void* const event = memory::BumpAllocate(8);
        work.incoming[0] = reinterpret_cast<unsigned>(event);
        work.stage = 3;
        if (event != nullptr) message::Construct_625ad0(event);
        work.stage = -1;
        break;
    }
    case 0x30: {
        void* const world = GlobalPointer(::nfs::race::PublishedRaceStatus::Address());
        if (At<Word>(world, 0x1960) != 0) break;
        void* const database = GlobalPointer(NFS_AT(bss_0091CF90));
        void* const settings = At<Pointer>(database, 0x10);
        if (At<unsigned char>(settings, 0xb0) > 0xf) break;
        void* const event = memory::BumpAllocate(0xc);
        work.incoming[0] = reinterpret_cast<unsigned>(event);
        work.stage = 4;
        if (event != nullptr) CodeAt<void NFS_THISCALL(void*, int)>(0x00624360u)(event, 0);
        work.stage = -1;
        break;
    }
    case 0x31: {
        void* const world = GlobalPointer(::nfs::race::PublishedRaceStatus::Address());
        if (At<Word>(world, 0x1960) != 0) break;
        void* const event = memory::BumpAllocate(0xc);
        work.incoming[0] = reinterpret_cast<unsigned>(event);
        work.stage = 5;
        if (event != nullptr) CodeAt<void NFS_THISCALL(void*, int)>(0x00631420u)(event, -1);
        work.stage = -1;
        break;
    }
    default: break;
    }
}

void FEngHud::RunInput(void* payload) {
    auto& work = *static_cast<InputWork*>(payload);
    void* const player = work.player;
    if (!work.self->ConfigureInput(work, player)) return;
    if (!work.queue->IsEmpty()) {
        void* const state = GlobalPointer(NFS_AT(bss_0091CB20));
        if (At<unsigned char>(state, 0x1e) == 0 && At<unsigned char>(state, 0x1f) == 0) {
            work.scratch = work.queue->GetAction();
            const unsigned low = static_cast<volatile FEngHud*>(work.self)->featureLow;
            const unsigned high = static_cast<volatile FEngHud*>(work.self)->featureHigh;
            if ((low | high) != 0) {
                void* const sample = work.scratch;
                const unsigned action = sample != nullptr ? At<Word>(sample, 0) : 0;
                work.self->DispatchInput(work, action, player);
            }
        }
    }
    while (!work.queue->IsEmpty()) work.queue->Advance();
}
void FEngHud::HandleInputBorrowed(volatile unsigned* incoming) {
    void* const player = reinterpret_cast<void*>(incoming[0]);
    InputWork work{this, incoming, player,
                   reinterpret_cast<message::ActionQueue*>(reinterpret_cast<unsigned char*>(this) + 0x30),
                   nullptr, -1};
    platform::RunWithRuntimeCleanup(&RunInput, &ReleaseInputEvent, &work);
}
void FEngHud::HandleInput(void* player) {
    volatile unsigned incoming[] = {reinterpret_cast<unsigned>(player)};
    HandleInputBorrowed(incoming);
}
void __attribute__((noipa, force_align_arg_pointer))
FEngHud::InputBody(FEngHud* self, volatile unsigned* incoming) { self->HandleInputBorrowed(incoming); }
// The native entry borrows and overwrites original S4, retaining the first player.
void NFS_THISCALL __attribute__((naked, noipa)) FEngHud::HandleInputStorage(FEngHud*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&FEngHud::InputBody) : "eax", "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0057c660, nfs::frontend::FEngHud::HandleInputStorage);
NFS_DIAGNOSTIC_CODE(0x0057c660, nfs::frontend::FEngHud::HandleInputStorage);
