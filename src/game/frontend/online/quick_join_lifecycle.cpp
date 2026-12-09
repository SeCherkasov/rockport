#include "game/frontend/language/language_services.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/online/quick_join_detail.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
using namespace quick_join_detail;
struct OnlineQuickJoinScreen::Construction {
    OnlineQuickJoinScreen* screen;
    void* setup;
    volatile bool baseArmed = false;
};
void OnlineQuickJoinScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    state.screen->menu.Initialize(state.setup);
    const char* const heldPackage = Package(state.screen);
    state.baseArmed = true;
    View(state.screen)->menu.base.table = NFS_AT(rdata_0089E868);
    View(state.screen)->joinRequested = 0;
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(heldPackage), 0xb71b576du, 0xcdf0cc03u);
    state.screen->BuildChoices();
    state.baseArmed = false;
}
void OnlineQuickJoinScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.baseArmed) {
        state.baseArmed = false;
        state.screen->menu.Destroy();
    }
}
OnlineQuickJoinScreen* OnlineQuickJoinScreen::Initialize(void* setup) {
    Construction state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseBase, &state);
    return this;
}
void OnlineQuickJoinScreen::Destroy() {
    View(this)->menu.base.table = NFS_AT(rdata_0089E868);
    menu.Destroy();
}
OnlineQuickJoinScreen* OnlineQuickJoinScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0)
        memory::runtime::Release(this);
    return this;
}
struct OnlineQuickJoinScreen::Allocation {
    void* const volatile* setup;
    OnlineQuickJoinScreen* result = nullptr;
    volatile bool armed = false;
};
void OnlineQuickJoinScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.result = static_cast<OnlineQuickJoinScreen*>(memory::runtime::Allocate(0x14c));
    state.armed = true;
    if (state.result != nullptr) state.result->Initialize(*state.setup);
    state.armed = false;
}
void OnlineQuickJoinScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.result);
    }
}
OnlineQuickJoinScreen* OnlineQuickJoinScreen::Create(void* const volatile& setup) {
    Allocation state{&setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
}  // namespace nfs::frontend
