#include "game/frontend/screens/arrayscrollermenu.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/garage/garage_car_selection_detail.h"

namespace nfs::frontend {
using namespace garage_car_detail;

struct GarageCarSelectionScreen::Lifetime {
    GarageCarSelectionScreen* screen;
    void* setup;
    int credit = -1;
};

void GarageCarSelectionScreen::ReleaseOne(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    const int credit = state.credit--;
    if (credit == 3)
        state.screen->handling.Destroy();
    else if (credit == 2)
        state.screen->topSpeed.Destroy();
    else if (credit == 1)
        state.screen->acceleration.Destroy();
    else if (credit == 0)
        ::nfs::frontend::ArrayScrollerMenu::Destroy(state.screen);
}

void GarageCarSelectionScreen::ReleaseRemaining(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    while (state.credit >= 0)
        platform::RunWithRuntimeCleanup(ReleaseOne, ReleaseRemaining, payload);
}

void GarageCarSelectionScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    ArrayScrollerMenu::Initialize(screen, state.setup, 5, 2, 1);
    state.credit = 0;
    View(screen)->base.table = NFS_AT(rdata_008B801C, 0xc);
    View(screen)->cars.table = NFS_AT(rdata_008B801C);
    screen->acceleration.control.Initialize();
    View(screen)->acceleration.control.table = NFS_AT(rdata_0089B070, 0x28);
    state.credit = 1;
    screen->topSpeed.control.Initialize();
    View(screen)->topSpeed.control.table = NFS_AT(rdata_0089B070, 0x28);
    state.credit = 2;
    screen->handling.control.Initialize();
    View(screen)->handling.control.table = NFS_AT(rdata_0089B070, 0x28);
    View(screen)->previewRecord = nullptr;
    View(screen)->previewTick = 0;
    state.credit = 3;
    View(screen)->selectionRequested = 0;
    View(screen)->cars.activateOnPress = 1;
    screen->BuildIcons();
    state.credit = -1;
}

GarageCarSelectionScreen* GarageCarSelectionScreen::Initialize(void* setup) {
    Lifetime state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseRemaining, &state);
    return this;
}

void GarageCarSelectionScreen::Destroy() {
    View(this)->base.table = NFS_AT(rdata_008B801C, 0xc);
    View(this)->cars.table = NFS_AT(rdata_008B801C);
    View(this)->handling.control.table = NFS_AT(rdata_0089B070);
    View(this)->topSpeed.control.table = NFS_AT(rdata_0089B070);
    View(this)->acceleration.control.table = NFS_AT(rdata_0089B070);
    ::nfs::frontend::ArrayScrollerMenu::Destroy(this);
}

GarageCarSelectionScreen* GarageCarSelectionScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0)
        memory::runtime::Release(this);
    return this;
}

struct GarageCarSelectionScreen::Allocation {
    void* const volatile* setup;
    GarageCarSelectionScreen* block = nullptr;
    GarageCarSelectionScreen* result = nullptr;
    bool armed = false;
};

void GarageCarSelectionScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<GarageCarSelectionScreen*>(
        memory::runtime::Allocate(sizeof(GarageCarSelectionScreen)));
    state.armed = true;
    if (state.block != nullptr)
        state.result = state.block->Initialize(*state.setup);
    state.armed = false;
}

void GarageCarSelectionScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (!state.armed)
        return;
    state.armed = false;
    ::nfs::memory::runtime::Release(state.block);
}

GarageCarSelectionScreen* GarageCarSelectionScreen::Create(void* const volatile& setup) {
    Allocation state{&setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}

} // namespace nfs::frontend
