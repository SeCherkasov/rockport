#include "game/frontend/screens/profile_selection_detail.h"

namespace nfs::frontend {
using namespace profile_selection_detail;

struct ProfileSelectionScreen::RowConstruction {
    unsigned key;
    unsigned payload;
    unsigned table;
    IconPanelItem* row = nullptr;
    volatile bool credited = false;
};
void ProfileSelectionScreen::ConstructRow(void* payload) {
    auto& state = *static_cast<RowConstruction*>(payload);
    state.row = static_cast<IconPanelItem*>(memory::runtime::Allocate(0x4c));
    state.credited = true;
    if (state.row != nullptr) {
        state.row->Initialize(state.key, Pointer(state.payload), nullptr);
        auto* const row = static_cast<volatile IconPanelItem*>(state.row);
        row->table = state.table;
        row->unk_45 = 1;
    }
    // Each native placement credit ends before publishing or linking the row.
    state.credited = false;
}
void ProfileSelectionScreen::ReleaseRow(void* payload) {
    auto& state = *static_cast<RowConstruction*>(payload);
    if (state.credited) {
        state.credited = false;
        memory::runtime::Release(state.row);
    }
}
IconPanelItem* ProfileSelectionScreen::MakeRow(unsigned key, unsigned payload, unsigned table) {
    RowConstruction state{key, payload, table};
    platform::RunWithRuntimeCleanup(ConstructRow, ReleaseRow, &state);
    return state.row;
}
void ProfileSelectionScreen::BuildProfileRows() {
    auto* const live = static_cast<volatile ProfileSelectionScreen*>(this);
    live->profileRow = MakeRow(0x228b7e32u, 0x001c8aceu, NFS_AT(rdata_0089CC78));
    base.AppendOption(MakeRow(0x43798644u, 0x55423473u, NFS_AT(rdata_0089CC78, 0x18)));
    base.AppendOption(MakeRow(0x2287e063u, 0x0018ecffu, NFS_AT(rdata_0089CC78, 8)));
    base.AppendOption(live->profileRow);
    base.AppendOption(MakeRow(0x0d9035ceu, 0x56b00632u, NFS_AT(rdata_0089CC78, 0x10)));
    InitializeRowSelection();
    RefreshNameGroup();
}
void ProfileSelectionScreen::InitializeRowSelection() {
    auto* const live = static_cast<volatile ProfileSelectionScreen*>(this);
    const unsigned answer = ButtonByte_571e80(live->base.base.packageName);
    if (live->base.active != 0) {
        live->base.scroller.suspended = 0;
        live->base.selectionPending = 1;
        live->base.selectionRestored = 0;
        live->base.selectionWord = 0;
    }
    using SetSelection = void NFS_THISCALL(void*, unsigned);
    void* const table = Pointer(live->base.scroller.table);
    SetSelection* const select = At<SetSelection*>(table, 0x40);
    select(&base.scroller, answer);
}
}  // namespace nfs::frontend
