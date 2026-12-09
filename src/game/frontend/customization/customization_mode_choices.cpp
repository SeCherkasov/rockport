#include "game/frontend/customization/customization_mode_detail.h"
#include "game/frontend/flow/content_mode.h"

namespace nfs::frontend {
using namespace customization_mode_detail;

struct CustomizationModeScreen::OptionConstruction {
    unsigned key;
    unsigned help;
    unsigned table;
    IconPanelItem* block = nullptr;
    bool credited = false;
};

void CustomizationModeScreen::ConstructOption(void* payload) {
    auto& state = *static_cast<OptionConstruction*>(payload);
    state.block = static_cast<IconPanelItem*>(memory::runtime::Allocate(0x4c));
    state.credited = true;
    if (state.block != nullptr) {
        state.block->Initialize(state.key, Pointer(state.help), nullptr);
        At<unsigned>(state.block) = state.table;
    }
    // Ownership passes to AppendOption, which is outside the placement credit.
    state.credited = false;
}

void CustomizationModeScreen::ReleaseOption(void* payload) {
    auto& state = *static_cast<OptionConstruction*>(payload);
    if (state.credited) {
        state.credited = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}

void CustomizationModeScreen::AppendChoice(unsigned key, unsigned help,
                                            unsigned table) {
    OptionConstruction state{key, help, table};
    platform::RunWithRuntimeCleanup(ConstructOption, ReleaseOption, &state);
    menu.AppendOption(state.block);
}

void CustomizationModeScreen::RestoreButtonSelection(unsigned button) {
    if (At<unsigned char>(this, 0x129) != 0) {
        // The accepted scroller prefix has a separate progress byte at +0x11c.
        At<unsigned char>(this, 0x11c) = 0;
        At<unsigned char>(this, 0x119) = 1;
        At<unsigned char>(this, 0x11a) = 0;
        At<unsigned>(this, 0x110) = 0;
    }
    using SelectButton = void NFS_THISCALL(void*, unsigned);
    void* const list = &menu.scroller;
    void* const table = At<void*>(list);
    auto* const select = At<SelectButton*>(table, 0x40);
    select(list, button);
}

void CustomizationModeScreen::BuildChoices() {
    if (::nfs::frontend::ContentMode::Current() == 0) {
        AppendChoice(0xe6313967u, 0xb5e8f82fu,
                     NFS_AT(rdata_008B7518, 0x70));
    }
    AppendChoice(0x2a49b5e2u, 0x25bbd4c3u,
                 NFS_AT(rdata_008B7518, 0x78));
    const unsigned button = ButtonByte_571e80(Package());
    RestoreButtonSelection(button);
    ShowRide_5a3b60(World());
}
}  // namespace nfs::frontend
