#include "game/memory/runtime_memory.h"
#include "game/frontend/garage/paint_selection_detail.h"

namespace nfs::frontend {
struct PaintSelectionScreen::Lifetime {
    PaintSelectionScreen* screen;
    const void* setup;
    bool armed=false;
};
void PaintSelectionScreen::ConstructBody(void* payload) {
    auto& state=*static_cast<Lifetime*>(payload);
    state.screen->parts.Initialize(state.setup);
    state.armed=true;
    View(state.screen)->parts.menu.base.table=NFS_AT(rdata_008B7EF8);
    View(state.screen)->namedPalette=1;
    state.screen->RefreshSelection();
    state.armed=false;
}
void PaintSelectionScreen::ReleaseBase(void* payload) {
    auto& state=*static_cast<Lifetime*>(payload);
    if (!state.armed) return;
    state.armed=false;
    state.screen->parts.Destroy();
}
PaintSelectionScreen* PaintSelectionScreen::Initialize(const void* setup) {
    Lifetime state{this,setup};
    platform::RunWithRuntimeCleanup(ConstructBody,ReleaseBase,&state);
    return this;
}
void PaintSelectionScreen::Destroy() {
    View(this)->parts.menu.base.table=NFS_AT(rdata_008B7EF8);
    parts.Destroy();
}
PaintSelectionScreen* PaintSelectionScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags)&1u)!=0) memory::runtime::Release(this);
    return this;
}
struct PaintSelectionScreen::Allocation {
    const void* const volatile* setup;
    PaintSelectionScreen* block=nullptr;
    PaintSelectionScreen* result=nullptr;
    bool armed=false;
};
void PaintSelectionScreen::AllocateBody(void* payload) {
    auto& state=*static_cast<Allocation*>(payload);
    state.block=static_cast<PaintSelectionScreen*>(memory::runtime::Allocate(sizeof(PaintSelectionScreen)));
    state.armed=true;
    if (state.block!=nullptr) state.result=state.block->Initialize(*state.setup);
    state.armed=false;
}
void PaintSelectionScreen::ReleaseAllocation(void* payload) {
    auto& state=*static_cast<Allocation*>(payload);
    if (!state.armed) return;
    state.armed=false;
    ::nfs::memory::runtime::Release(state.block);
}
PaintSelectionScreen* PaintSelectionScreen::Create(const void* const volatile& setup) {
    Allocation state{&setup};
    platform::RunWithRuntimeCleanup(AllocateBody,ReleaseAllocation,&state);
    return state.result;
}
} // namespace nfs::frontend
