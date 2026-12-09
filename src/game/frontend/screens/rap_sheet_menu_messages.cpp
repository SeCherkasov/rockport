#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/rap_sheet_login_screen.h"
#include "game/frontend/packages/package_manager.h"
#include "game/frontend/screens/rap_sheet_main_menu_screen.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { unsigned HashFormatted(const char*, ...); }
namespace nfs::frontend {
// Existing public operations; their accepted provider contracts are unchanged.
unsigned char ButtonByte_571e80(const char*);
void SelectAttachedByKey_515e90(const char*, const void*);

void SetLastButton_571eb0(const char*, unsigned char);
namespace {
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
void* World() { return *reinterpret_cast<void* const volatile*>(NFS_AT(bss_0091CF90)); }
void* Engine() { return *reinterpret_cast<void* const volatile*>(NFS_AT(publishedFrontendController)); }
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
void LeaveRapSheetMode() { Field<unsigned>(World(), 0x12c) &= ~0x200u; }
void SwitchScreen(unsigned name) {
    ScreenPackageStack::Switch(Engine(), Text(name), 0, 0, 0);
}
}

void RapSheetLoginScreen::DispatchMessage(RapSheetLoginScreen* self, unsigned key,
                                          volatile unsigned* incoming) {
    auto* const fields = static_cast<volatile RapSheetLoginScreen*>(self);
    if (key == 0x911ab364u) {
        fields->messageFlag = 1;
        return;
    }
    if (key == 0x406415e3u || key == 0x7eabca56u) {
        const unsigned mode = fields->mode;
        if (mode == 0 || mode == 2) {
            using Action = void NFS_THISCALL(void*, unsigned);
            void* const service = *reinterpret_cast<void* const volatile*>(NFS_AT(bss_00911FA8));
            ::nfs::CodeAt<Action>(0x004ae940u)(service, mode == 0 ? 0x67u : 0x68u);
        }
        fields->mode = 3;
        return;
    }
    if (key != 0xe1fde1d1u) return;
    if (fields->messageFlag != 0) {
        SwitchScreen(NFS_AT(rdata_0089D1F0));
        LeaveRapSheetMode();
        return;
    }
    const unsigned mode = fields->mode;
    self->OpenAfterLogin(incoming, mode == 2 || mode == 3);
}

void RapSheetLoginScreen::OpenAfterLogin(volatile unsigned* incoming, bool completed) {
    // Native completed arm holds the engine before rewriting the public cells;
    // the retry arm reads it only after all four stores.
    void* const heldEngine = completed ? Engine() : nullptr;
    incoming[3] = 0;
    incoming[2] = 0;
    incoming[1] = completed ? 0u : 2u;
    incoming[0] = completed ? NFS_AT(rdata_0089D370) : NFS_AT(rdata_0089D384);
    auto* const stack = static_cast<ScreenPackageStack*>(completed ? heldEngine : Engine());
    stack->OpenBorrowed(ScreenPackageStack::OpenKind::Switch, {incoming});
}

void RapSheetMainMenuScreen::ReplayHighlightedButton() {
    auto* const fields = static_cast<volatile RapSheetMainMenuScreen*>(this);
    const auto answer = ButtonByte_571e80(static_cast<const char*>(fields->base.package));
    const unsigned button = answer != 0 ? answer : 1u;
    const char* const package = static_cast<const char*>(fields->base.package);
    const unsigned key = ::nfs::str::HashFormatted(Text(NFS_AT(rdata_0089D408)), button);
    SelectAttachedByKey_515e90(package, reinterpret_cast<const void*>(key));
}

void RapSheetMainMenuScreen::OpenPendingPage() {
    auto* const fields = static_cast<volatile RapSheetMainMenuScreen*>(this);
    const unsigned page = fields->pendingPage + 0x325f5995u;
    unsigned button;
    switch (page) {
        case 0: SwitchScreen(NFS_AT(rdata_0089D3F8)); button = 1; break;
        case 1: SwitchScreen(NFS_AT(rdata_0089D3E8)); button = 2; break;
        case 2: SwitchScreen(NFS_AT(rdata_0089D3D8)); button = 3; break;
        case 3: SwitchScreen(NFS_AT(rdata_0089D3C8)); button = 4; break;
        case 4: SwitchScreen(NFS_AT(rdata_0089D3B8)); button = 5; break;
        case 5: SwitchScreen(NFS_AT(rdata_0089D3A0)); button = 6; break;
        default:
            SwitchScreen(NFS_AT(rdata_0089D1F0));
            LeaveRapSheetMode();
            button = 1;
            break;
    }
    // Screen switching can replace this borrowed package field.
    SetLastButton_571eb0(static_cast<const char*>(fields->base.package),
                         static_cast<unsigned char>(button));
}

void RapSheetMainMenuScreen::DispatchMessage(RapSheetMainMenuScreen* self, unsigned key,
                                             volatile unsigned* incoming) {
    auto* const fields = static_cast<volatile RapSheetMainMenuScreen*>(self);
    if (key == 0x35f8620bu) {
        self->ReplayHighlightedButton();
    } else if (key == 0x0c407210u) {
        void* const record = reinterpret_cast<void*>(incoming[1]);
        fields->pendingPage = Field<unsigned>(record, 0x10);
    } else if (key == 0x08b84a5cu) {
        // Native52C803 captures package before the holder callback52C807.
        void* const package = fields->base.package;

        void* const holder = FEPackageManager::Current();
        using Pick = void* NFS_THISCALL(void*, void*);
        void* const found = ::nfs::CodeAt<Pick>(0x00591d90u)(holder, package);
        void* const entry = found != nullptr ? Field<void*>(found, 0x8c) : nullptr;
        fields->pendingPage = Field<unsigned>(::nfs::Opaque(entry), 0x10);
    } else if (key == 0x7eabca56u) {
        void* const record = reinterpret_cast<void*>(incoming[1]);
        const unsigned picked = Field<unsigned>(record, 0x10);
        if (fields->selectedPage != picked) {
            SelectAttachedByKey_515e90(static_cast<const char*>(fields->base.package),
                                      reinterpret_cast<const void*>(picked));
        } else {
            const char* const package = static_cast<const char*>(fields->base.package);
            void* const engine = Engine();
            ScreenEventQueue::QueueForName(
                reinterpret_cast<const ScreenPackageStack*>(engine), 0x0c407210u, package,
                static_cast<int>(reinterpret_cast<unsigned>(record)), 0xff);
        }
    } else if (key == 0xabc08912u) {
        void* const record = reinterpret_cast<void*>(incoming[1]);
        fields->selectedPage = Field<unsigned>(record, 0x10);
    } else if (key == 0xe1fde1d1u) {
        self->OpenPendingPage();
    }
}

// Capture only the original public key and borrow its four argument cells.
// Private native saved homes/register residues are not part of these void handlers.
#define MENU_MESSAGE(Screen) \
void NFS_THISCALL Screen::HandleMessage(Screen*, unsigned, void*, unsigned, unsigned) { \
    asm volatile("movl 4(%%esp),%%eax\n\tleal 4(%%esp),%%edx\n\t" \
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t" \
        "addl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $16" \
        :: "i"(&DispatchMessage) : "memory"); \
}
MENU_MESSAGE(RapSheetLoginScreen)
MENU_MESSAGE(RapSheetMainMenuScreen)
#undef MENU_MESSAGE
}  // namespace nfs::frontend
NFS_BIND_CODE(0x0052c670, nfs::frontend::RapSheetLoginScreen::HandleMessage);
NFS_DIAGNOSTIC_CODE(0x0052c670, nfs::frontend::RapSheetLoginScreen::HandleMessage);
NFS_BIND_CODE(0x0052c790, nfs::frontend::RapSheetMainMenuScreen::HandleMessage);
NFS_DIAGNOSTIC_CODE(0x0052c790, nfs::frontend::RapSheetMainMenuScreen::HandleMessage);
