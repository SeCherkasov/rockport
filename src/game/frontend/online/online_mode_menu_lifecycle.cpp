#include "game/frontend/language/language_services.h"
#include "game/frontend/online/online_mode_menu_detail.h"

namespace nfs::frontend {
using namespace online_mode_menu_detail;

struct OnlineModeMenuScreen::Lifetime {
    OnlineModeMenuScreen* screen;
    void* setup;
    bool baseCredited = false;
};

void OnlineModeMenuScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.baseCredited) {
        state.baseCredited = false;
        state.screen->menu.Destroy();
    }
}

void OnlineModeMenuScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    screen->menu.Initialize(state.setup);
    state.baseCredited = true;
    At<unsigned>(screen) = NFS_AT(rdata_008B7DF8, 0x20);
    screen->BuildOptions();
    screen->RefreshLabels();
    state.baseCredited = false;
}

OnlineModeMenuScreen* OnlineModeMenuScreen::Initialize(void* setup) {
    Lifetime state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseBase, &state);
    return this;
}

void OnlineModeMenuScreen::Destroy() {
    At<unsigned>(this) = NFS_AT(rdata_008B7DF8, 0x20);
    menu.Destroy();
}

OnlineModeMenuScreen* OnlineModeMenuScreen::Delete(const volatile unsigned char* flags) {
    Destroy();
    if ((*flags & 1u) != 0) {
        memory::runtime::Release(this);
    }
    return this;
}

struct OnlineModeMenuScreen::Allocation {
    const volatile unsigned& setup;
    OnlineModeMenuScreen* block = nullptr;
    OnlineModeMenuScreen* result = nullptr;
    bool credited = false;
};

void OnlineModeMenuScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<OnlineModeMenuScreen*>(memory::runtime::Allocate(0x148));
    state.credited = true;
    if (state.block != nullptr) {
        // The mode factory reads its original setup word after allocation.
        void* const setup = Pointer(state.setup);
        state.result = state.block->Initialize(setup);
    }
    state.credited = false;
}

void OnlineModeMenuScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.credited) {
        state.credited = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}

OnlineModeMenuScreen* OnlineModeMenuScreen::Create(const volatile unsigned& setup) {
    Allocation state{setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}

const char* OnlineModeMenuScreen::Package() const {
    return At<const char*>(this, 0x10);
}

void OnlineModeMenuScreen::RefreshLabels() {
    menu.Refresh();
    void* const world = World();
    const unsigned flags = At<unsigned>(world, 0x12c);
    unsigned caption = 0x1f203817u;
    if ((flags & 0x48u) != 0) {
        caption = 0x6703b807u;
    } else if ((flags & 4u) != 0 && At<unsigned char>(world) == 2) {
        caption = 0x43c825edu;
    }
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(Package()), 0xb71b576du, caption);
}
}  // namespace nfs::frontend
