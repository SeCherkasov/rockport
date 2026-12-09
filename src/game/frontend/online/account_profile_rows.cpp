#include "game/frontend/online/account_profile_detail.h"

namespace nfs::frontend {
using namespace account_profile_detail;

struct OnlineAccountProfileScreen::InputConstruction {
    void* block = nullptr;
    void* result = nullptr;
    volatile bool credited = false;
};
void OnlineAccountProfileScreen::ConstructInput(void* payload) {
    auto& state = *static_cast<InputConstruction*>(payload);
    state.block = memory::runtime::Allocate(0x1a4);
    state.credited = true;
    if (state.block != nullptr) {
        const auto* const settings = reinterpret_cast<const OnlineSettings*>(
            static_cast<const unsigned char*>(World()) + 0x134);
        state.result = sweep52::Construct_5219b0(state.block, settings->accountName);
    }
    // Native state -1 precedes publication and attachment to the menu ring.
    state.credited = false;
}
void OnlineAccountProfileScreen::ReleaseInput(void* payload) {
    auto& state = *static_cast<InputConstruction*>(payload);
    if (state.credited) {
        state.credited = false;
        memory::runtime::Release(state.block);
    }
}
void OnlineAccountProfileScreen::BuildNameInput() {
    InputConstruction state;
    platform::RunWithRuntimeCleanup(ConstructInput, ReleaseInput, &state);
    static_cast<volatile OnlineAccountProfileScreen*>(this)->nameInput = state.result;
    AttachSample(&menu, state.result);
    menu.SetInitialOption(1);
}
}  // namespace nfs::frontend
