#include "game/memory/runtime_memory.h"
#include "game/frontend/career/career_main_detail.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
using namespace career_main_detail;
struct CareerMainScreen::Construction {
    CareerMainScreen* screen;
    void* setup;
    volatile bool baseArmed = false;
};
void CareerMainScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.baseArmed) {
        state.baseArmed = false;
        state.screen->menu.Destroy();
    }
}
void CareerMainScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    state.screen->menu.Initialize(state.setup);
    state.baseArmed = true;
    static_cast<volatile CareerMainScreen*>(state.screen)->menu.base.table = NFS_AT(rdata_0089E750);
    state.screen->BuildMenu();
    state.baseArmed = false;
}
CareerMainScreen* CareerMainScreen::Initialize(void* setup) {
    Construction state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseBase, &state);
    return this;
}
void CareerMainScreen::Destroy() {
    static_cast<volatile CareerMainScreen*>(this)->menu.base.table = NFS_AT(rdata_0089E750);
    menu.Destroy();
}
CareerMainScreen* CareerMainScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0)
        memory::runtime::Release(this);
    return this;
}
struct CareerMainScreen::Allocation {
    void* const volatile* setupCell;
    CareerMainScreen* result = nullptr;
    volatile bool armed = false;
};
void CareerMainScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.result = static_cast<CareerMainScreen*>(memory::runtime::Allocate(0x148));
    state.armed = true;
    if (state.result != nullptr) state.result->Initialize(*state.setupCell);
    state.armed = false;
}
void CareerMainScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.armed) {
        state.armed = false;
        // Native mode-factory placement cleanup for the career branch.
        ::nfs::memory::runtime::Release(state.result);
    }
}
CareerMainScreen* CareerMainScreen::Create(void* const volatile& setupCell) {
    Allocation state{&setupCell};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
}  // namespace nfs::frontend
