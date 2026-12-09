#include "game/frontend/language/package_text.h"
#include "game/frontend/screens/profile_selection_detail.h"

namespace nfs::frontend {
using namespace profile_selection_detail;

struct ProfileSelectionScreen::Lifetime {
    ProfileSelectionScreen* screen;
    void* setup;
    volatile bool baseCredited = false;
};
void ProfileSelectionScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.baseCredited) {
        state.baseCredited = false;
        state.screen->base.Destroy();
    }
}
void ProfileSelectionScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    screen->base.Initialize(state.setup);
    state.baseCredited = true;
    At<unsigned>(screen) = Table();
    screen->BuildProfileRows();
    const char* const package = static_cast<volatile ProfileSelectionScreen*>(screen)->base.base.packageName;
    const char* const label = reinterpret_cast<const char*>(FindOrFallback(0xbcb18f38u));
    FormatPackageText(const_cast<char*>(package), 0x42adb44cu, label);
    state.baseCredited = false;
}
ProfileSelectionScreen* ProfileSelectionScreen::Initialize(void* setup) {
    Lifetime state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseBase, &state);
    return this;
}
void ProfileSelectionScreen::Destroy() {
    At<unsigned>(this) = Table();
    base.Destroy();
}
ProfileSelectionScreen* ProfileSelectionScreen::Delete(const volatile unsigned char* flags) {
    Destroy();
    if ((*flags & 1u) != 0) {
        memory::runtime::Release(this);
    }
    return this;
}

struct ProfileSelectionScreen::Allocation {
    const volatile unsigned& setup;
    ProfileSelectionScreen* block = nullptr;
    ProfileSelectionScreen* result = nullptr;
    volatile bool credited = false;
};
void ProfileSelectionScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<ProfileSelectionScreen*>(memory::runtime::Allocate(0x14c));
    state.credited = true;
    if (state.block != nullptr) {
        state.result = state.block->Initialize(Pointer(state.setup));
    }
    state.credited = false;
}
void ProfileSelectionScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.credited) {
        state.credited = false;
        memory::runtime::Release(state.block);
    }
}
ProfileSelectionScreen* ProfileSelectionScreen::Create(const volatile unsigned& setup) {
    Allocation state{setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
}  // namespace nfs::frontend
