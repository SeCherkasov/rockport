#include "game/runtime/flow/manager.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/main_menu_transition.h"
#include "game/message/names/message_resource_names.h"
#include "game/input/replay/session.h"
#include "core/original_data/shared/objects.h"
#include "game/frontend/original_data/objects.h"
#include "game/frontend/screens/quit_to_frontend_event.h"
#include "game/frontend/database/frontend_database.h"
#include "game/attrib/profiles/licensed_music_catalogue.h"
#include "game/frontend/career/career_settings.h"
#include "game/frontend/career/rival_career_flow.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/save/memory_card_dialog_detail.h"
#include "game/frontend/flow/boot_flow_manager.h"
#include "game/frontend/engine/fengine.h"
#include "game/save/storage_interface.h"
#include "platform/runtime_cleanup.h"
namespace nfs::audio {
int NFS_THISCALL Bind_4aecb0(void*, void*, unsigned);
unsigned NFS_THISCALL PublishOnHeldOrReset(void*, unsigned);
}

namespace nfs::memory {
    void* BumpAllocate(unsigned);
    void* AccountForBlock(void*);
}


namespace nfs::input {
    unsigned GetData_660100(unsigned, unsigned);
}

namespace nfs::frontend {
bool NFS_THISCALL NameExists_516b50(void*, const char*);
void* NFS_THISCALL LookupName(void*, const char*);
void NFS_THISCALL AnnouncePair_51abc0(void*, unsigned);
void IJoyHelper_EmulateMemoryCardLibrary(int);
using namespace memory_card_dialog_detail;
namespace {
unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}
using CallbackFn = void(unsigned);
constexpr auto kProfile = NFS_DATA_LOCATION(bss_0091CF90);
constexpr auto kRegistry = NFS_DATA_LOCATION(publishedFrontendController);
constexpr auto kFlags = [] { return NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState()); };
constexpr auto kFrontEnd = NFS_DATA_LOCATION(bss_0091CB20);
// Native failed-construction funclet 8712E0 supplies the allocation's size word.
__attribute__((naked, noipa)) void ReleaseEventStorage(void*, unsigned) {
    asm volatile("push 8(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 8(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
                 :: "i"(&memory::AccountForBlock) : "memory");
}

struct EventConstruction {
    void* block = nullptr;
    volatile bool credited = false;
};
void ConstructEvent(void* payload) {
    auto& state = *static_cast<EventConstruction*>(payload);
    state.block = memory::BumpAllocate(0x10);
    state.credited = true;
    if (state.block != nullptr) {
        ::nfs::frontend::QuitToFrontendEvent::ConstructEntry(state.block, 1, 0);
    }
    state.credited = false;
}

void ReleaseEventCredit(void* payload) {
    auto& state = *static_cast<EventConstruction*>(payload);
    if (state.credited) {
        state.credited = false;
        ReleaseEventStorage(state.block, 0x10);
    }
}
}  // namespace
void MemoryCardDialogScreen::PushPendingScreen(unsigned second) {
    const auto name = Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().secondWord));
    ::nfs::frontend::ScreenPackageStack::Switch(Engine(), reinterpret_cast<unsigned char*>(name),
                      reinterpret_cast<void*>(second), nullptr, 0);
}

void MemoryCardDialogScreen::SettleProfile(void* profile) {
    At<unsigned>(profile, 0x12c) = 0u;

    void* const again = Global<void*>(NFS_LOCATION_ADDRESS(kProfile));
    bool settle = At<unsigned char>(again, 0x3) == 0u;
    const unsigned flags = Global<unsigned>(NFS_LOCATION_ADDRESS(kFlags));
    if (!settle && (flags & 0xf0u) == 0x10u &&
        Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_18)) == 0x8867412du) {
        settle = true;
    }
    if (!settle) {
        const unsigned kind = Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_20));
        settle = kind == 0x01000000u || kind == 0x03000000u ||
                 kind == 0x05000000u;
    }

    if (settle) {
        Global<unsigned>(NFS_LOCATION_ADDRESS(kFlags)) = (flags & 0xfffffff1u) | 0x1u;
        cFrontendDatabase::RestoreProfileBackup(static_cast<cFrontendDatabase*>(again));
        At<unsigned>(Global<void*>(NFS_LOCATION_ADDRESS(kProfile)), 0x12c) |= 0x100u;
        return;
    }

    // 0x0056308F: neither, so the career object at +0x10 decides for itself.
    void* const held = At<void*>(again, 0x10);
    if ((At<unsigned char>(held, 0xac) & 0x1u) != 0u) {
        CareerSettings::ResumeCareer(reinterpret_cast<CareerSettings*>(Bytes(held, 0xa8)));
    } else {
        CareerSettings::StartCareer(reinterpret_cast<CareerSettings*>(Bytes(held, 0xa8)), 1);
    }
}

void MemoryCardDialogScreen::ApplyExitDestination(unsigned flags) {
    if ((flags & 0x00400000u) != 0u) {
        // 0x005630DC.
        ::nfs::frontend::RivalCareerFlow::Advance(::nfs::frontend::RivalCareerFlow::Current());
    } else if ((flags & 0x00010000u) != 0u) {
        if (Global<int>(NFS_AT(publishedGameFlow, 0x20)) == 3) {
            ::nfs::frontend::ScreenPackageStack::Pop(
                Global<void*>(NFS_LOCATION_ADDRESS(kRegistry)), 1);
            void* const held = Global<void*>(NFS_LOCATION_ADDRESS(kProfile));
            if (At<unsigned char>(held, 0x3) != 0u) {
                At<unsigned>(held, 0x12c) = 0u;
                At<unsigned>(Global<void*>(NFS_LOCATION_ADDRESS(kProfile)), 0x12c) |= 0x2u;
                PushPendingScreen(0u);
            }
        } else {
            EventConstruction event;
            platform::RunWithRuntimeCleanup(ConstructEvent, ReleaseEventCredit, &event);
        }
    } else {
        const unsigned shape = flags & 0xfu;
        if (shape == 1u) {
            // 0x0056319E.
            if (View(this)->closeMailbox != 0u) {
                View(this)->closeMailbox = 0u;
                void* const registry = Global<void*>(NFS_LOCATION_ADDRESS(kRegistry));
                const bool known = NameExists_516b50(
                    registry, ::nfs::message::resource_names::SmsMailboxesPackage());
                ::nfs::frontend::ScreenPackageStack::Pop(
                    registry, known ? 1 : 0);
            } else {
                ::nfs::frontend::ScreenPackageStack::Pop(
                    Global<void*>(NFS_LOCATION_ADDRESS(kRegistry)), 1);
            }
        } else if (shape == 2u) {
            PushPendingScreen(At<unsigned>(Global<void*>(NFS_LOCATION_ADDRESS(kFrontEnd)), 0x50));
        } else if (shape == 3u) {
            // 0x00563183 falls into the arm above it.
            ::nfs::frontend::ScreenPackageStack::Pop(
                Global<void*>(NFS_LOCATION_ADDRESS(kRegistry)), 1);
            PushPendingScreen(At<unsigned>(Global<void*>(NFS_LOCATION_ADDRESS(kFrontEnd)), 0x50));
        }
    }

    // 0x005631D6: the same byte the shape-1 arm may already have cleared.
    if (View(this)->closeMailbox != 0u) {
        View(this)->closeMailbox = 0u;
    }

}

void MemoryCardDialogScreen::PublishProfileAudio() {
    void* held = At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kProfile)), 0x10);
    const unsigned published = audio::PublishOnHeldOrReset(
        Global<void*>(NFS_AT(bss_00911FA8)), At<unsigned>(held, 0x70));
    At<unsigned>(At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kProfile)), 0x10), 0x70) = published;

    audio::Bind_4aecb0(
        Global<void*>(NFS_AT(bss_00911FA8)),
        Bytes(At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kProfile)), 0x10), 0x4c), 0xbf800000u);

    attrib::LicensedMusicCatalogue::RebuildEntryMasks(1);

    void* const owner = LookupName(
        Global<void*>(NFS_LOCATION_ADDRESS(kRegistry)), Global<const char*>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().package)));
    if (owner != nullptr) {
        void* const node = At<void*>(owner, 0x3c);
        if (node != nullptr) {
            At<unsigned char>(node, 0x28) = 1u;
        }
    }

}

void MemoryCardDialogScreen::CompletePendingCallback() {
    // 0x0056324F: the callback runs before anything is cleared, and the word
    // at 0x0091CBC4 is carried across the clearing in esi.
    CallbackFn* const callback = Global<CallbackFn*>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_10));
    const unsigned carried = Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_18));
    if (callback != nullptr) {
        callback(Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_14)));
    }

    void* const frontEnd = Global<void*>(NFS_LOCATION_ADDRESS(kFrontEnd));
    Global<unsigned>(NFS_LOCATION_ADDRESS(kFlags)) = 0u;
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().package)) = 0u;
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().secondWord)) = 0u;
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().firstWord)) = 0u;
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_10)) = 0u;
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_14)) = 0u;
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_24)) = 0u;
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_28)) = 0u;
    Global<unsigned char>(NFS_ADDR(::nfs::frontend::MainMenuTransition::AcceptedProfile())) = 0u;
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().previousMode)) = 0u;
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_20)) = 0u;
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_18)) = carried;

    if (At<unsigned char>(frontEnd, 0x18) != 0u) {
        BootFlowManager::StepBack(BootFlowManager::Current(), 0xff);
        void* const again = Global<void*>(NFS_LOCATION_ADDRESS(kFrontEnd));
        void* const target = At<void*>(again, 0xc8);
        At<unsigned char>(again, 0x18) = 0u;
        static_cast<::nfs::save::StorageInterface*>(target)->UpdateFlags(0u, 0x4000u);
    }

}

void MemoryCardDialogScreen::BroadcastCompletion() {
    // 0x005632E7: one emit per node of the chain at the registry's +0x08.
    void* const registry = Global<void*>(NFS_LOCATION_ADDRESS(kRegistry));
    void* const chain = reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(At<void*>(registry, 0)) + 0xd8u);
    if (chain != nullptr) {
        void* node = At<void*>(chain, 0x8);
        while (node != nullptr) {
            static_cast<::nfs::frontend::FEngine*>(At<void*>(registry, 0x0))->QueueMessage(
                reinterpret_cast<void*>(0x7e998e5eu), nullptr, node,
                reinterpret_cast<void*>(0xffffffffu), nullptr);
            node = At<void*>(node, 0x4);
        }
    }

    At<unsigned char>(Global<void*>(NFS_LOCATION_ADDRESS(kFrontEnd)), 0x23) = 0u;

}

void MemoryCardDialogScreen::ResetPendingMonitor() {
    void* const settled = Global<void*>(NFS_LOCATION_ADDRESS(kFrontEnd));
    if (At<unsigned char>(settled, 0x2c) == 0u) {
        return;
    }
    At<unsigned>(settled, 0x38) = 0u;
    At<unsigned char>(settled, 0x14) = 0u;
    At<unsigned>(settled, 0x40) = 0xau;
    At<unsigned short>(settled, 0x48) = 0u;

    if (::nfs::replay::PlaybackStateWord() == 0u) {
        static_cast<save::StorageInterface*>(At<void*>(settled, 0xc8))->SetMonitor(0);
    }
    if (::nfs::replay::PlaybackStateWord() != 0u) {
        IJoyHelper_EmulateMemoryCardLibrary(__builtin_bit_cast(int, input::GetData_660100(8, 9)));
    }
}

void MemoryCardDialogScreen::CompleteExit() {
    AnnouncePair_51abc0(
        reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kFlags)), Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_18)));

    void* const profile = Global<void*>(NFS_LOCATION_ADDRESS(kProfile));
    if (((At<unsigned>(profile, 0x12c) >> 8) & 0x1u) != 0u &&
        Global<int>(NFS_AT(publishedGameFlow, 0x20)) == 3) {
        SettleProfile(profile);
    }

    ApplyExitDestination(Global<unsigned>(NFS_LOCATION_ADDRESS(kFlags)));
    PublishProfileAudio();
    CompletePendingCallback();
    BroadcastCompletion();
    ResetPendingMonitor();
}

}  // namespace nfs::frontend
