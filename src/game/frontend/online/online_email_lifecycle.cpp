#include "game/memory/runtime_memory.h"
#include "game/frontend/online/online_email_detail.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
using namespace online_email_detail;
struct OnlineEmailEntryScreen::Construction {
    OnlineEmailEntryScreen* screen;
    void* setup;
    volatile bool baseArmed = false;
};
void OnlineEmailEntryScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.baseArmed) {
        state.baseArmed = false;
        state.screen->menu.Destroy();
    }
}
void OnlineEmailEntryScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    state.screen->menu.Initialize(state.setup);
    state.baseArmed = true;
    static_cast<volatile OnlineEmailEntryScreen*>(state.screen)->menu.table = NFS_AT(rdata_0089E820);
    state.screen->BuildInput();
    state.baseArmed = false;
}
OnlineEmailEntryScreen* OnlineEmailEntryScreen::Initialize(void* setup) {
    Construction state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseBase, &state);
    return this;
}
void OnlineEmailEntryScreen::Destroy() {
    static_cast<volatile OnlineEmailEntryScreen*>(this)->menu.table = NFS_AT(rdata_0089E820);
    menu.Destroy();
}
OnlineEmailEntryScreen* OnlineEmailEntryScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0)
        memory::runtime::Release(this);
    return this;
}
struct OnlineEmailEntryScreen::Allocation {
    void* const volatile* setup;
    OnlineEmailEntryScreen* result = nullptr;
    volatile bool armed = false;
};
void OnlineEmailEntryScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.result = static_cast<OnlineEmailEntryScreen*>(memory::runtime::Allocate(0x124));
    state.armed = true;
    if (state.result != nullptr) state.result->Initialize(*state.setup);
    state.armed = false;
}
void OnlineEmailEntryScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.result);
    }
}
OnlineEmailEntryScreen* OnlineEmailEntryScreen::Create(void* const volatile& setup) {
    Allocation state{&setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
}  // namespace nfs::frontend
