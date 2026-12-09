#include "game/frontend/language/package_text.h"
#include "game/frontend/screens/memory_card_profile_detail.h"

namespace nfs::frontend {
using namespace memory_card_profile_detail;

struct MemoryCardProfileScreen::Lifetime {
    MemoryCardProfileScreen* screen;
    void* setup;
    volatile bool baseCredited = false;
};
void MemoryCardProfileScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.baseCredited) {
        state.baseCredited = false;
        state.screen->base.Destroy();
    }
}
void MemoryCardProfileScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    screen->base.Initialize(state.setup);
    state.baseCredited = true;
    At<unsigned>(screen) = Table();
    screen->BuildOptions();
    const char* const package = static_cast<volatile MemoryCardProfileScreen*>(screen)->base.base.packageName;
    const char* const label = reinterpret_cast<const char*>(FindOrFallback(0xe6f55df0u));
    FormatPackageText(const_cast<char*>(package), 0x42adb44cu, label);
    state.baseCredited = false;
}
MemoryCardProfileScreen* MemoryCardProfileScreen::Initialize(void* setup) {
    Lifetime state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseBase, &state);
    return this;
}
void MemoryCardProfileScreen::Destroy() {
    At<unsigned>(this) = Table();
    base.Destroy();
}
MemoryCardProfileScreen* MemoryCardProfileScreen::Delete(const volatile unsigned char* flags) {
    Destroy();
    if ((*flags & 1u) != 0) {
        memory::runtime::Release(this);
    }
    return this;
}

struct MemoryCardProfileScreen::Allocation {
    const volatile unsigned& setup;
    MemoryCardProfileScreen* block = nullptr;
    MemoryCardProfileScreen* result = nullptr;
    volatile bool credited = false;
};
void MemoryCardProfileScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<MemoryCardProfileScreen*>(memory::runtime::Allocate(0x148));
    state.credited = true;
    if (state.block != nullptr) {
        state.result = state.block->Initialize(Pointer(state.setup));
    }
    state.credited = false;
}
void MemoryCardProfileScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.credited) {
        state.credited = false;
        memory::runtime::Release(state.block);
    }
}
MemoryCardProfileScreen* MemoryCardProfileScreen::Create(const volatile unsigned& setup) {
    Allocation state{setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
}  // namespace nfs::frontend
