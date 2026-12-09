#include "game/frontend/career/rap_sheet_pursuit_records.h"

#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
struct RapSheetPursuitRecordsScreen::Lifetime {
    RapSheetPursuitRecordsScreen* screen;
    void* setup;
    bool credited = false;
};
void RapSheetPursuitRecordsScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.credited) {
        state.credited = false;
        state.screen->menu.Destroy();
    }
}
void RapSheetPursuitRecordsScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    screen->menu.Initialize(state.setup);
    state.credited = true;
    auto* const fields = static_cast<volatile RapSheetPursuitRecordsScreen*>(screen);
    fields->menu.table = NFS_AT(rdata_0089E650, 0x18);
    fields->actionKey = 0;
    fields->recordCount = 0;
    fields->focusedKey = 0;
    screen->Populate();
    state.credited = false;
}
RapSheetPursuitRecordsScreen* RapSheetPursuitRecordsScreen::Initialize(void* setup) {
    Lifetime state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseBase, &state);
    return this;
}
void RapSheetPursuitRecordsScreen::Destroy() {
    static_cast<volatile RapSheetPursuitRecordsScreen*>(this)->menu.table =
        NFS_AT(rdata_0089E650, 0x18);
    menu.Destroy();
}
RapSheetPursuitRecordsScreen* RapSheetPursuitRecordsScreen::Delete(
    const volatile unsigned& flags) {
    Destroy();
    const auto& lowFlags = reinterpret_cast<const volatile unsigned char&>(flags);
    if ((lowFlags & 1u) != 0) memory::runtime::Release(this);
    return this;
}
struct RapSheetPursuitRecordsScreen::Allocation {
    void* const& setup;
    RapSheetPursuitRecordsScreen* block = nullptr;
    RapSheetPursuitRecordsScreen* result = nullptr;
    bool credited = false;
};
void RapSheetPursuitRecordsScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.credited) {
        state.credited = false;
        using Release = void(void*, const void*, unsigned);
        ::nfs::memory::runtime::Release(state.block);
    }
}
void RapSheetPursuitRecordsScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<RapSheetPursuitRecordsScreen*>(
        memory::runtime::Allocate(sizeof(RapSheetPursuitRecordsScreen)));
    state.credited = true;
    if (state.block != nullptr) {
        // The physical setup cell is read after Allocate, as in 5711D2.
        void* setup = static_cast<void* const volatile&>(state.setup);
        state.result = state.block->Initialize(setup);
    }
    state.credited = false;
}
RapSheetPursuitRecordsScreen* RapSheetPursuitRecordsScreen::Create(void* const& setup) {
    Allocation state{setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
}  // namespace nfs::frontend
