#include "game/frontend/language/language_services.h"
#include "game/frontend/customization/customization_mode_detail.h"

namespace nfs::frontend {
using namespace customization_mode_detail;

struct CustomizationModeScreen::Lifetime {
    CustomizationModeScreen* screen;
    void* setup;
    bool baseCredited = false;
};

void CustomizationModeScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.baseCredited) {
        state.baseCredited = false;
        state.screen->menu.Destroy();
    }
}

void CustomizationModeScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    screen->menu.Initialize(state.setup);
    state.baseCredited = true;
    At<unsigned>(screen) = NFS_AT(rdata_008B7DF8, 0xc);
    screen->BuildChoices();
    screen->RefreshLabels();
    state.baseCredited = false;
}

CustomizationModeScreen* CustomizationModeScreen::Initialize(void* setup) {
    Lifetime state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseBase, &state);
    return this;
}

void CustomizationModeScreen::Destroy() {
    At<unsigned>(this) = NFS_AT(rdata_008B7DF8, 0xc);
    menu.Destroy();
}

CustomizationModeScreen* CustomizationModeScreen::Delete(const volatile unsigned char* flags) {
    Destroy();
    if ((*flags & 1u) != 0) {
        memory::runtime::Release(this);
    }
    return this;
}

struct CustomizationModeScreen::Allocation {
    const volatile unsigned& setup;
    CustomizationModeScreen* block = nullptr;
    CustomizationModeScreen* result = nullptr;
    bool credited = false;
};

void CustomizationModeScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<CustomizationModeScreen*>(memory::runtime::Allocate(0x148));
    state.credited = true;
    if (state.block != nullptr) {
        // The mode factory reads its original setup word after allocation.
        void* const setup = Pointer(state.setup);
        state.result = state.block->Initialize(setup);
    }
    state.credited = false;
}

void CustomizationModeScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.credited) {
        state.credited = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}

CustomizationModeScreen* CustomizationModeScreen::Create(const volatile unsigned& setup) {
    Allocation state{setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}

const char* CustomizationModeScreen::Package() const {
    return At<const char*>(this, 0x10);
}

void CustomizationModeScreen::PublishCaptions() {
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(Package()), 0x03c458c1u, 0xcdf0cc03u);
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(Package()), 0xb5c74226u, 0xcdf0cc03u);
}

void CustomizationModeScreen::RefreshLabels() {
    menu.Refresh();
    PublishCaptions();
}
}  // namespace nfs::frontend
