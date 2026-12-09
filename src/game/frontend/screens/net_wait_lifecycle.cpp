#include "game/frontend/screens/net_wait_screen.h"
#include "game/frontend/screens/base_screen.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
namespace {
BaseScreen& Base(NetWaitScreen* screen) { return *reinterpret_cast<BaseScreen*>(screen); }
}
struct NetWaitScreen::Construction {
    NetWaitScreen* screen;
    void* setup;
    bool armed = false;
};
void NetWaitScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const screen = state.screen;
    Base(screen).Initialize(state.setup);
    auto* const fields = static_cast<volatile NetWaitScreen*>(screen);
    *reinterpret_cast<volatile unsigned*>(screen) = NFS_AT(rdata_0089E9EC);
    fields->waitDialog = nullptr;
    fields->deadlineTicks = 0;
    state.armed = true;
    fields->closed = 0;
    screen->RefreshPage();
    state.armed = false;
}
void NetWaitScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.armed) {
        state.armed = false;
        Base(state.screen).Destroy();
    }
}
NetWaitScreen* NetWaitScreen::Initialize(void* setup) {
    Construction state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseBase, &state);
    return this;
}
void NetWaitScreen::Destroy() {
    *reinterpret_cast<volatile unsigned*>(this) = NFS_AT(rdata_0089E9EC);
    Base(this).Destroy();
}
NetWaitScreen* NetWaitScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0)
        memory::runtime::Release(this);
    return this;
}
struct NetWaitScreen::Allocation {
    void* const volatile* setup;
    NetWaitScreen* block = nullptr;
    NetWaitScreen* result = nullptr;
    bool armed = false;
};
void NetWaitScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<NetWaitScreen*>(memory::runtime::Allocate(sizeof(NetWaitScreen)));
    state.armed = true;
    if (state.block != nullptr) state.result = state.block->Initialize(*state.setup);
    state.armed = false;
}
void NetWaitScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}
NetWaitScreen* NetWaitScreen::Create(void* const volatile& setup) {
    Allocation state{&setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
} // namespace nfs::frontend
