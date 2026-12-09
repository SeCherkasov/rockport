#include "game/frontend/career/rap_sheet_pursuit_levels.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
struct RapSheetPursuitLevelsScreen::Construction {
    RapSheetPursuitLevelsScreen* screen;
    void* setup;
    bool armed = false;
};
void RapSheetPursuitLevelsScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const screen = state.screen;
    screen->base.Initialize(state.setup);
    // Native enters state 0 before publishing the derived table and fields.
    state.armed = true;
    auto* const fields = static_cast<volatile RapSheetPursuitLevelsScreen*>(screen);
    fields->base.table = NFS_AT(rdata_0089EAE8, 0x10);
    fields->selectedKey = 0;
    fields->currentButtonKey = 0;
    fields->focusedKey = 0;
    screen->PublishRows();
    state.armed = false;
}
void RapSheetPursuitLevelsScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.armed) {
        state.armed = false;
        state.screen->base.Destroy();
    }
}
RapSheetPursuitLevelsScreen* RapSheetPursuitLevelsScreen::Initialize(void* setup) {
    Construction state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseBase, &state);
    return this;
}
void RapSheetPursuitLevelsScreen::Destroy() {
    static_cast<volatile RapSheetPursuitLevelsScreen*>(this)->base.table =
        NFS_AT(rdata_0089EAE8, 0x10);
    base.Destroy();
}
RapSheetPursuitLevelsScreen* RapSheetPursuitLevelsScreen::Delete(
    const volatile unsigned& flags) {
    Destroy();
    if ((reinterpret_cast<const volatile unsigned char&>(flags) & 1u) != 0)
        memory::runtime::Release(this);
    return this;
}
struct RapSheetPursuitLevelsScreen::Allocation {
    void* const volatile* setup;
    RapSheetPursuitLevelsScreen* block = nullptr;
    RapSheetPursuitLevelsScreen* result = nullptr;
    bool armed = false;
};
void RapSheetPursuitLevelsScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<RapSheetPursuitLevelsScreen*>(
        memory::runtime::Allocate(sizeof(RapSheetPursuitLevelsScreen)));
    state.armed = true;
    if (state.block != nullptr) state.result = state.block->Initialize(*state.setup);
    state.armed = false;
}
void RapSheetPursuitLevelsScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.armed) {
        state.armed = false;
        // Descriptor is the native 8719A0 factory unwind boundary.
        ::nfs::memory::runtime::Release(state.block);
    }
}
RapSheetPursuitLevelsScreen* RapSheetPursuitLevelsScreen::Create(
    void* const volatile& setup) {
    Allocation state{&setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
}
