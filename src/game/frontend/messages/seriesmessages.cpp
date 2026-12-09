#include "game/runtime/flow/manager.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/screens/unpause_event.h"
#include "game/frontend/screens/quit_to_frontend_event.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/save/memory_card.h"
#include "game/frontend/screens/postracepursuitscreen.h"

#include "core/hook.h"
#include "game/race/parameters/race_parameters.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
}
namespace nfs::memory {
void* BumpAllocate(unsigned);
void* AccountForBlock(void*);
}
namespace nfs::race { void* NFS_THISCALL RecordAt_5dbed0(void*, unsigned); }

namespace nfs::frontend {
namespace {
template<class T> T Read(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> T Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
// The native failed-event funclets keep size as a second physical word.
__attribute__((naked, noipa)) void ReleaseEvent(void*, unsigned) {
    asm volatile("push 8(%%esp)\n\tpush 8(%%esp)\n\tcall %P0\n\t"
                 "add $8,%%esp\n\tret" :: "i"(&memory::AccountForBlock));
}
}

struct PostRacePursuitScreen::MessageFrame {
    PostRacePursuitScreen* owner;
    volatile unsigned* allocationCell;
    unsigned message;
    void* payload;
    unsigned third;
    unsigned fourth;
    volatile int stage = -1;
};

void NFS_THISCALL PostRacePursuitScreen::Notify(
    PostRacePursuitScreen*, unsigned, void*, unsigned, unsigned) {
    // Retain the actual packet, including the scratch word at entry S+0x10.
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $16"
                 :: "i"(&PostRacePursuitScreen::NotifyArguments));
}
void NFS_THISCALL PostRacePursuitScreen::NotifyListener(
    void*, unsigned, void*, unsigned, unsigned) {
    asm volatile("sub $0x2c,%%ecx\n\tjmp %P0"
                 :: "i"(&PostRacePursuitScreen::Notify));
}
void PostRacePursuitScreen::NotifyArguments(PostRacePursuitScreen* self,
                                           volatile unsigned* packet) {
    // Native captures all four values before the base notification callback.
    void* const second = reinterpret_cast<void*>(packet[1]);
    const unsigned fourth = packet[3];
    const unsigned message = packet[0];
    const unsigned third = packet[2];
    MessageFrame state{self, packet + 3, message, second, third, fourth};
    platform::RunWithRuntimeCleanup(NotifyStorage, ReleaseMessage, &state);
}
void PostRacePursuitScreen::ReleaseMessage(void* payload) {
    auto& state = *static_cast<MessageFrame*>(payload);
    const int stage = state.stage;
    state.stage = -1;
    if (stage == 0 || stage == 1) {
        void* const block = reinterpret_cast<void*>(*state.allocationCell);
        ReleaseEvent(block, stage == 0 ? 0x10u : 8u);
    }
}
void PostRacePursuitScreen::NotifyStorage(void* payload) {
    auto& state = *static_cast<MessageFrame*>(payload);
    PostRacePursuitScreen* const self = state.owner;
    auto* const fields = static_cast<volatile PostRacePursuitScreen*>(self);
    self->scroller.HandleMessage(state.message, state.payload, state.third, state.fourth);
    if (state.message == 0xc519bfc3u) {
        if (Global<int>(NFS_AT(publishedGameFlow, 0x20)) == 3) {
            fields->page = fields->page != 1u ? 1u : 0u;
        } else {
            const unsigned page = fields->page;
            fields->page = page == 1u ? 2u : (page != 2u ? 1u : 0u);
        }
        RefreshContent(self);
        return;
    }
    if (state.message != 0x406415e3u) return;
    if (Global<int>(NFS_AT(publishedGameFlow, 0x20)) == 3) {
        const unsigned flags = Read<unsigned>(
            Global<void*>(NFS_AT(bss_0091CF90)), 0x12c);
        ::nfs::frontend::ScreenPackageStack::Switch(Global<void*>(NFS_AT(publishedFrontendController)),
            reinterpret_cast<unsigned char*>((flags & 4u) != 0
                ? NFS_AT(rdata_0089CE1C) : NFS_AT(rdata_0089D998)), nullptr, nullptr, 0);
        return;
    }

    bool wide = false;
    void* const session = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    if (session != nullptr && Read<int>(session, 0x1960) == 1) {
        void* const record = race::RecordAt_5dbed0(session, 0);
        if (Read<unsigned char>(record, 0x21) != 0) {
            const auto* const parameters = static_cast<const race::RaceParameters*>(
                Read<void*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()), 0x1968));
            wide = parameters->ReadFlag(0x2b1f54f6u, 7u) != 0;
        }
    }
    if (wide) {
        const unsigned flags = Read<unsigned>(
            Global<void*>(NFS_AT(bss_0091CF90)), 0x12c);
        if ((flags & 2u) != 0 &&
            static_cast<MemoryCard*>(Global<void*>(NFS_AT(bss_0091CB20)))
                ->IsSaveAllowed(0) != 0) {
            MainMenuTransition::Request(nullptr, nullptr, 0x100b1u, nullptr, nullptr, nullptr, nullptr);
            return;
        }
        void* const block = memory::BumpAllocate(0x10);
        *state.allocationCell = reinterpret_cast<unsigned>(block);
        state.stage = 0;
        if (block != nullptr) ::nfs::frontend::QuitToFrontendEvent::ConstructEntry(block, 1, 0);
    } else {
        void* const block = memory::BumpAllocate(8);
        *state.allocationCell = reinterpret_cast<unsigned>(block);
        state.stage = 1;
        if (block != nullptr) ::nfs::frontend::UnpauseEvent::ConstructEntry(block);
    }
    state.stage = -1;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a7ae0, nfs::frontend::PostRacePursuitScreen::Notify);
NFS_DIAGNOSTIC_CODE(0x005a7ae0, nfs::frontend::PostRacePursuitScreen::Notify);
NFS_BIND_CODE(0x005a9100, nfs::frontend::PostRacePursuitScreen::NotifyListener);
NFS_DIAGNOSTIC_CODE(0x005a9100, nfs::frontend::PostRacePursuitScreen::NotifyListener);
