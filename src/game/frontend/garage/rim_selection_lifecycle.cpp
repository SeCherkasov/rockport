#include "game/memory/runtime_memory.h"
#include "game/frontend/garage/rim_selection_detail.h"

namespace nfs::frontend {
using namespace rim_selection_detail;

struct RimSelectionScreen::Lifetime {
    RimSelectionScreen* screen;
    const void* setup;
    bool armed = false;
};

void RimSelectionScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    state.screen->parts.Initialize(state.setup);
    state.armed = true;
    View(state.screen)->parts.menu.base.table = NFS_AT(rdata_008B7FA0, 0x3c);
    View(state.screen)->diameter = 15;
    View(state.screen)->minimumDiameter = 15;
    View(state.screen)->maximumDiameter = 15;
    state.screen->Setup();
    state.armed = false;
}

void RimSelectionScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (!state.armed)
        return;
    state.armed = false;
    state.screen->parts.Destroy();
}

RimSelectionScreen* RimSelectionScreen::Initialize(const void* setup) {
    Lifetime state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseBase, &state);
    return this;
}

void RimSelectionScreen::Destroy() {
    View(this)->parts.menu.base.table = NFS_AT(rdata_008B7FA0, 0x3c);
    parts.Destroy();
}

RimSelectionScreen* RimSelectionScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0)
        memory::runtime::Release(this);
    return this;
}

struct RimSelectionScreen::Allocation {
    const void* const volatile* setup;
    RimSelectionScreen* block = nullptr;
    RimSelectionScreen* result = nullptr;
    bool armed = false;
};

void RimSelectionScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<RimSelectionScreen*>(
        memory::runtime::Allocate(sizeof(RimSelectionScreen)));
    state.armed = true;
    if (state.block != nullptr)
        state.result = state.block->Initialize(*state.setup);
    state.armed = false;
}

void RimSelectionScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (!state.armed)
        return;
    state.armed = false;
    ::nfs::memory::runtime::Release(state.block);
}

RimSelectionScreen* RimSelectionScreen::Create(const void* const volatile& setup) {
    Allocation state{&setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}

} // namespace nfs::frontend
