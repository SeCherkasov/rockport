#include "game/memory/scalar_deleting_entry.h"
#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/settings_main_screen.h"
#include "game/frontend/screens/pause_menu_screen.h"

#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/unreferenced/objects.h"


namespace nfs::frontend {
namespace {
struct Construction {
    PauseMenuScreen* screen;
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
    auto* const fields = static_cast<volatile PauseMenuScreen*>(screen);
    fields->menu.base.table = NFS_AT(rdata_0089E58C, 0x14);
    const unsigned argument = reinterpret_cast<const volatile unsigned*>(state.setup)[2];
    fields->restricted = argument != 0;
    fields->menu.scroller.targetColor = 0xffffae40u;
    fields->menu.scroller.sourceColor = 0x00ffae40u;
    void* const database = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90));
    void* const profile = *reinterpret_cast<void* volatile*>(static_cast<unsigned char*>(database) + 0x10);
    *reinterpret_cast<volatile unsigned*>(static_cast<unsigned char*>(profile) + 0x24) = 0;
    // 54FED0 arms the base only after the non-calling initialization stores.
    state.baseArmed = true;
    screen->Refresh();
    state.baseArmed = false;
}

struct ScreenAllocation {
    void* const* setupCell;
    bool otherScreen;
    void* volatile allocation = nullptr;
    void* result = nullptr;
    volatile bool armed = false;
};
void ReleaseScreenAllocation(void* payload) {
    auto& state = *static_cast<ScreenAllocation*>(payload);
    if (state.armed) {
        state.armed = false;
        const unsigned type = state.otherScreen ? NFS_AT(rdata_008A07F0) : NFS_AT(rdata_00897964);
        ::nfs::memory::runtime::Release(state.allocation);
    }
}
void AllocateScreen(void* payload) {
    auto& state = *static_cast<ScreenAllocation*>(payload);
    state.allocation = ::nfs::memory::runtime::Allocate(0x14c);
    state.armed = true;
    void* const allocation = state.allocation;
    if (allocation != nullptr) {
        // The factory reads its actual incoming argument after allocation.
        void* const setup = *static_cast<void* const volatile*>(state.setupCell);
        state.result = state.otherScreen
            ? static_cast<void*>(SettingsMainScreen::Initialize(
                  static_cast<SettingsMainScreen*>(allocation), setup))
            : static_cast<PauseMenuScreen*>(allocation)->Initialize(setup);
    }
    state.armed = false;
}
}

PauseMenuScreen* PauseMenuScreen::Initialize(void* setup) {
    Construction state{this, setup};
    platform::RunWithRuntimeCleanup(Construct, ReleaseBase, &state);
    return this;
}

void PauseMenuScreen::Destroy() {
    static_cast<volatile PauseMenuScreen*>(this)->menu.base.table = NFS_AT(rdata_0089E58C, 0x14);
    menu.Destroy();
}

void* PauseMenuScreen::Create(void* const& setup) {
    void* const database = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90));
    const unsigned flags = *reinterpret_cast<volatile unsigned*>(static_cast<unsigned char*>(database) + 0x12c);
    ScreenAllocation state{&setup, (flags & 0x10u) != 0};
    platform::RunWithRuntimeCleanup(AllocateScreen, ReleaseScreenAllocation, &state);
    return state.result;
}

unsigned PauseMenuScreen::FilterNavigation(unsigned key, const unsigned& fallback) {
    if (key == 0x480c9a58u && static_cast<volatile PauseMenuScreen*>(this)->restricted != 0)
        return 0xffffffffu;
    return static_cast<const volatile unsigned&>(fallback);
}

namespace {
static_assert(offsetof(PauseMenuScreen, menu) == 0);

__attribute__((naked, noipa, no_icf))
void NFS_THISCALL DestroyPauseMenuScreen(PauseMenuScreen*) {
    asm volatile("movl %[table], (%%ecx)\n\tjmp %P[base]"
        : : [table] "i"(NFS_AT(rdata_0089E58C, 0x14)),
            [base] "i"(&IconScrollerMenu::DestroyStorage) : "memory");
}

__attribute__((naked, noipa, no_icf))
PauseMenuScreen* NFS_THISCALL DeletePauseMenuScreen(PauseMenuScreen*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(&DestroyPauseMenuScreen, &memory::runtime::Release);
}

}  // namespace
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00546350, nfs::frontend::DestroyPauseMenuScreen);
NFS_DIAGNOSTIC_CODE(0x00546350, nfs::frontend::DestroyPauseMenuScreen);
NFS_BIND_CODE(0x0054fef0, nfs::frontend::DeletePauseMenuScreen);
NFS_DIAGNOSTIC_CODE(0x0054fef0, nfs::frontend::DeletePauseMenuScreen);
