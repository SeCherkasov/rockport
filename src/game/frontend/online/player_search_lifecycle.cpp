#include "game/frontend/online/player_search_detail.h"

namespace nfs::frontend {
using namespace player_search_detail;

struct OnlinePlayerSearchScreen::Lifetime {
    OnlinePlayerSearchScreen* screen;
    void* setup;
    volatile bool baseCredited = false;
};
void OnlinePlayerSearchScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.baseCredited) {
        state.baseCredited = false;
        state.screen->base.Destroy();
    }
}
void OnlinePlayerSearchScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    screen->base.Initialize(state.setup);
    At<unsigned>(screen) = NFS_AT(rdata_0089B310, 0x10);
    auto* const live = static_cast<volatile OnlinePlayerSearchScreen*>(screen);
    live->unk_30 = 0;
    live->edited = 0;
    At<unsigned>(Pointer(NFS_AT(bss_0091CA9C))) = 0;
    At<unsigned>(Pointer(NFS_AT(bss_0091CAA0))) = 0;
    At<unsigned>(Pointer(NFS_AT(bss_0091CAA4))) = 0;
    At<unsigned>(Pointer(NFS_AT(bss_0091CAA8))) = 0;
    state.baseCredited = true;
    screen->ResetInput();
    state.baseCredited = false;
}
OnlinePlayerSearchScreen* OnlinePlayerSearchScreen::Initialize(void* setup) {
    Lifetime state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseBase, &state);
    return this;
}
void OnlinePlayerSearchScreen::DestroyBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    At<unsigned>(screen) = NFS_AT(rdata_0089B310, 0x10);
    state.baseCredited = true;
    screen->base.EndTextInput();
    state.baseCredited = false;
    screen->base.Destroy();
}
void OnlinePlayerSearchScreen::Destroy() {
    Lifetime state{this, nullptr};
    platform::RunWithRuntimeCleanup(DestroyBody, ReleaseBase, &state);
}
OnlinePlayerSearchScreen* OnlinePlayerSearchScreen::Delete(
    const volatile unsigned char* flags) {
    Destroy();
    if ((*flags & 1u) != 0) {
        memory::runtime::Release(this);
    }
    return this;
}

struct OnlinePlayerSearchScreen::Allocation {
    const volatile unsigned& setup;
    OnlinePlayerSearchScreen* block = nullptr;
    OnlinePlayerSearchScreen* result = nullptr;
    volatile bool credited = false;
};
void OnlinePlayerSearchScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<OnlinePlayerSearchScreen*>(memory::runtime::Allocate(0x38));
    state.credited = true;
    if (state.block != nullptr) {
        state.result = state.block->Initialize(Pointer(state.setup));
    }
    state.credited = false;
}
void OnlinePlayerSearchScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.credited) {
        state.credited = false;
        memory::runtime::Release(state.block);
    }
}
OnlinePlayerSearchScreen* OnlinePlayerSearchScreen::Create(const volatile unsigned& setup) {
    Allocation state{setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
}  // namespace nfs::frontend
