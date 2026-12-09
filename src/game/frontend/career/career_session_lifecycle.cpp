#include "game/memory/runtime_memory.h"
#include "game/frontend/career/career_session_detail.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
using namespace career_session_detail;
struct CareerSessionScreen::Construction {
    CareerSessionScreen* screen;
    void* setup;
    volatile bool baseArmed = false;
};
void CareerSessionScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.baseArmed) {
        state.baseArmed = false;
        state.screen->menu.Destroy();
    }
}
void CareerSessionScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    state.screen->menu.Initialize(state.setup);
    state.baseArmed = true;
    static_cast<volatile CareerSessionScreen*>(state.screen)->menu.base.table = NFS_AT(rdata_0089E750, 0x14);
    state.screen->BuildMenu();
    state.baseArmed = false;
}
CareerSessionScreen* CareerSessionScreen::Initialize(void* setup) {
    Construction state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseBase, &state);
    return this;
}
void CareerSessionScreen::Destroy() {
    static_cast<volatile CareerSessionScreen*>(this)->menu.base.table = NFS_AT(rdata_0089E750, 0x14);
    menu.Destroy();
}
CareerSessionScreen* CareerSessionScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0)
        memory::runtime::Release(this);
    return this;
}
struct CareerSessionScreen::Allocation {
    void* const volatile* setupCell;
    CareerSessionScreen* result = nullptr;
    volatile bool armed = false;
};
void CareerSessionScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.result = static_cast<CareerSessionScreen*>(memory::runtime::Allocate(0x148));
    state.armed = true;
    if (state.result != nullptr) state.result->Initialize(*state.setupCell);
    state.armed = false;
}
void CareerSessionScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.armed) {
        state.armed = false;
        // Native mode-factory placement cleanup for the career-session branch.
        ::nfs::memory::runtime::Release(state.result);
    }
}
CareerSessionScreen* CareerSessionScreen::Create(void* const volatile& setupCell) {
    Allocation state{&setupCell};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
}  // namespace nfs::frontend
