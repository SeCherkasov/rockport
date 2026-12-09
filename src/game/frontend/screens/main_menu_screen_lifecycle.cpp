#include "game/frontend/screens/modal_presentation_state.h"
#include "game/net/link/network_link_runtime.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/frontend/screens/main_menu_screen.h"

#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
void ClosePool_78aed0();
}

namespace nfs::frontend {
namespace {
struct Construction {
    MainMenuScreen* screen;
    void* setup;
    volatile bool baseArmed = false;
};
void ReleaseBase(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.baseArmed) {
        state.baseArmed = false;
        state.screen->menu.Destroy();
    }
}
void Construct(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const screen = state.screen;
    screen->menu.Initialize(state.setup);
    state.baseArmed = true;
    auto* const fields = static_cast<volatile MainMenuScreen*>(screen);
    fields->menu.base.table = NFS_AT(rdata_0089EAD4);
    fields->statisticsVisible = 0;
    screen->ResetNetworkSession();
    screen->BuildOptions();
    state.baseArmed = false;
}
}

void MainMenuScreen::ResetNetworkSession() {
    net::NetworkLinkRuntime::Shutdown(reinterpret_cast<::nfs::net::OnlineSessionRuntimePrefix*>(::nfs::net::SessionRingOwner::GlobalAddress()));
    net::ClosePool_78aed0();
    void* const owned = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CA68));
    if (owned != nullptr) {
        using Delete = void NFS_THISCALL(void*, int);
        void* const table = *static_cast<void* volatile*>(owned);
        auto* const destroy = *static_cast<Delete* volatile*>(table);
        destroy(owned, 1);
    }
    auto* const flags = *reinterpret_cast<unsigned char* volatile*>(NFS_AT(bss_0091CAE0));
    asm volatile("" : : "r"(flags) : "memory");
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_0091CA68)) = 0;
    static_cast<void* volatile&>(::nfs::frontend::ActiveInGameDialogSlot()) = nullptr;
    *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_0091CA64)) = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_0091CA5C)) = 0;
    *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_0091CA65)) = 0;
    static_cast<volatile unsigned char*>(flags)[1] = 0;
}

MainMenuScreen* MainMenuScreen::Initialize(void* setup) {
    Construction state{this, setup};
    platform::RunWithRuntimeCleanup(Construct, ReleaseBase, &state);
    return this;
}
// Native54FD50 installs this table before entering the owned base lifetime.
void NFS_THISCALL MainMenuScreen::Destroy(MainMenuScreen* screen) {
    static_cast<volatile MainMenuScreen*>(screen)->menu.base.table = NFS_AT(rdata_0089EAD4);
    screen->menu.Destroy();
}

MainMenuScreen* MainMenuScreen::DeleteBorrowed(
    MainMenuScreen* screen, const volatile unsigned char* flags) {
    Destroy(screen);
    if ((*flags & 1u) != 0) memory::runtime::Release(screen);
    return screen;
}

// The native flag byte is observed after destruction, in the incoming S4 cell.
MainMenuScreen* NFS_THISCALL MainMenuScreen::Delete(
    MainMenuScreen* screen, unsigned flags) {
    return DeleteBorrowed(screen, reinterpret_cast<const volatile unsigned char*>(&flags));
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0054fd50, nfs::frontend::MainMenuScreen::Destroy);
NFS_DIAGNOSTIC_CODE(0x0054fd50, nfs::frontend::MainMenuScreen::Destroy);
NFS_BIND_CODE(0x0054fd30, nfs::frontend::MainMenuScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x0054fd30, nfs::frontend::MainMenuScreen::Delete);
