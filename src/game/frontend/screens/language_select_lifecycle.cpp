#include "game/time/published_clock_ticks.h"
#include "game/frontend/screens/language_select_screen.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {

namespace {
struct Construction {
    LanguageSelectScreen* screen;
    void* setup;
    volatile bool menuArmed = false;
};

void ReleaseMenu(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.menuArmed) {
        state.menuArmed = false;
        state.screen->menu.Destroy();
    }
}

void Construct(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const screen = state.screen;
    screen->menu.Initialize(state.setup);
    auto* const fields = static_cast<volatile LanguageSelectScreen*>(screen);
    fields->menu.base.table = NFS_AT(rdata_008A1D2C);
    fields->field_148 = 0;
    const bool active = fields->menu.active != 0;
    // Native 5A351B arms the completed menu after the active-byte read.
    state.menuArmed = true;
    if (active) {
        fields->menu.scroller.suspended = 0;
        fields->menu.scroller.expanding = 1;
        fields->menu.scroller.collapsing = 0;
        fields->menu.selectionWord = 0;
    }
    using ShowFn = void NFS_THISCALL(void*, unsigned);
    auto* const table = reinterpret_cast<ShowFn* const volatile*>(fields->menu.scroller.table);
    table[0x40u / sizeof(unsigned)](&screen->menu.scroller, 0u);
    screen->menu.Refresh();
    fields->field_148 = *reinterpret_cast<const volatile unsigned*>(NFS_AT(publishedWallClockTicks));
    state.menuArmed = false;
}
}  // namespace

// 5A34E0, 138 bytes; own state0 releases the completed IconScrollerMenu.
LanguageSelectScreen* LanguageSelectScreen::Initialize(void* setup) {
    Construction state{this, setup};
    platform::RunWithRuntimeCleanup(Construct, ReleaseMenu, &state);
    return this;
}

LanguageSelectScreen* NFS_THISCALL LanguageSelectScreen::ConstructStorage(
    LanguageSelectScreen* self, void* setup) {
    return self->Initialize(setup);
}

// Native597D60 publishes the derived table before entering the owned menu lifetime.
void NFS_THISCALL LanguageSelectScreen::Destroy(LanguageSelectScreen* screen) {
    static_cast<volatile LanguageSelectScreen*>(screen)->menu.base.table = NFS_AT(rdata_008A1D2C);
    screen->menu.Destroy();
}

LanguageSelectScreen* LanguageSelectScreen::DeleteBorrowed(
    LanguageSelectScreen* screen, const volatile unsigned char* flags) {
    Destroy(screen);
    if ((*flags & 1u) != 0) memory::runtime::Release(screen);
    return screen;
}

// Native5A3570 reads the incoming S4 byte only after destruction has returned.
LanguageSelectScreen* NFS_THISCALL LanguageSelectScreen::Delete(
    LanguageSelectScreen* screen, unsigned flags) {
    return DeleteBorrowed(screen, reinterpret_cast<const volatile unsigned char*>(&flags));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a34e0, nfs::frontend::LanguageSelectScreen::ConstructStorage);
NFS_DIAGNOSTIC_CODE(0x005a34e0, nfs::frontend::LanguageSelectScreen::ConstructStorage);

NFS_BIND_CODE(0x00597d60, nfs::frontend::LanguageSelectScreen::Destroy);
NFS_DIAGNOSTIC_CODE(0x00597d60, nfs::frontend::LanguageSelectScreen::Destroy);
NFS_BIND_CODE(0x005a3570, nfs::frontend::LanguageSelectScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x005a3570, nfs::frontend::LanguageSelectScreen::Delete);
