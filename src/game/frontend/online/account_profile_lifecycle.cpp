#include "game/frontend/online/account_profile_detail.h"

namespace nfs::frontend {
using namespace account_profile_detail;

struct OnlineAccountProfileScreen::Lifetime {
    OnlineAccountProfileScreen* screen;
    void* setup;
    volatile bool baseCredited = false;
};
void OnlineAccountProfileScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.baseCredited) {
        state.baseCredited = false;
        state.screen->menu.Destroy();
    }
}
void OnlineAccountProfileScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    screen->menu.Initialize(state.setup);
    state.baseCredited = true;
    At<unsigned>(screen) = NFS_AT(rdata_0089DC58, 0x10);
    static_cast<volatile OnlineAccountProfileScreen*>(screen)->accepted = 0;
    screen->BuildNameInput();
    state.baseCredited = false;
}
OnlineAccountProfileScreen* OnlineAccountProfileScreen::Initialize(void* setup) {
    Lifetime state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseBase, &state);
    return this;
}
void OnlineAccountProfileScreen::Destroy() {
    At<unsigned>(this) = NFS_AT(rdata_0089DC58, 0x10);
    menu.Destroy();
}
OnlineAccountProfileScreen* OnlineAccountProfileScreen::Delete(
    const volatile unsigned char* flags) {
    Destroy();
    if ((*flags & 1u) != 0) {
        memory::runtime::Release(this);
    }
    return this;
}

struct OnlineAccountProfileScreen::Allocation {
    const volatile unsigned& setup;
    OnlineAccountProfileScreen* block = nullptr;
    OnlineAccountProfileScreen* result = nullptr;
    volatile bool credited = false;
};
void OnlineAccountProfileScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<OnlineAccountProfileScreen*>(memory::runtime::Allocate(0x12c));
    state.credited = true;
    if (state.block != nullptr) {
        state.result = state.block->Initialize(Pointer(state.setup));
    }
    state.credited = false;
}
void OnlineAccountProfileScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.credited) {
        state.credited = false;
        memory::runtime::Release(state.block);
    }
}
OnlineAccountProfileScreen* OnlineAccountProfileScreen::Create(
    const volatile unsigned& setup) {
    Allocation state{setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
}  // namespace nfs::frontend
