#include "game/memory/runtime_memory.h"
#include "game/frontend/garage/part_style_selection_detail.h"

namespace nfs::frontend {
using namespace part_style_detail;

struct PartStyleSelectionScreen::Lifetime {
    PartStyleSelectionScreen* screen;
    const void* setup;
    bool armed = false;
};

void PartStyleSelectionScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    screen->parts.Initialize(state.setup);
    View(screen)->style = 0;
    View(screen)->parts.menu.base.table = NFS_AT(rdata_008B7FA0, 0x1c);
    state.armed = true;
    View(screen)->rememberedPositions[0] = 1;
    View(screen)->rememberedPositions[1] = 1;
    View(screen)->rememberedPositions[2] = 1;
    View(screen)->rememberedPositions[3] = 1;
    screen->Setup();
    state.armed = false;
}

void PartStyleSelectionScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (!state.armed)
        return;
    state.armed = false;
    state.screen->parts.Destroy();
}

PartStyleSelectionScreen* PartStyleSelectionScreen::Initialize(const void* setup) {
    Lifetime state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseBase, &state);
    return this;
}

void PartStyleSelectionScreen::Destroy() {
    View(this)->parts.menu.base.table = NFS_AT(rdata_008B7FA0, 0x1c);
    parts.Destroy();
}

PartStyleSelectionScreen* PartStyleSelectionScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0)
        memory::runtime::Release(this);
    return this;
}

struct PartStyleSelectionScreen::Allocation {
    const void* const volatile* setup;
    PartStyleSelectionScreen* block = nullptr;
    PartStyleSelectionScreen* result = nullptr;
    bool armed = false;
};

void PartStyleSelectionScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<PartStyleSelectionScreen*>(
        memory::runtime::Allocate(sizeof(PartStyleSelectionScreen)));
    state.armed = true;
    if (state.block != nullptr)
        state.result = state.block->Initialize(*state.setup);
    state.armed = false;
}

void PartStyleSelectionScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (!state.armed)
        return;
    state.armed = false;
    ::nfs::memory::runtime::Release(state.block);
}

PartStyleSelectionScreen* PartStyleSelectionScreen::Create(const void* const volatile& setup) {
    Allocation state{&setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}

} // namespace nfs::frontend
