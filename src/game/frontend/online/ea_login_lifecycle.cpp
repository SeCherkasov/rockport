#include "game/net/sessions/online_manager_storage.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/online/ea_login_detail.h"
#include "game/init/build_identity.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
using namespace ea_login_detail;
struct OnlineEALoginScreen::Lifetime {
    OnlineEALoginScreen* screen;
    void* setup;
    Credit credit = Credit::None;
};
void OnlineEALoginScreen::ReleaseStage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.credit == Credit::None) return;
    const auto releaseOne = [](void* payload) {
        auto& state = *static_cast<Lifetime*>(payload);
        if (state.credit == Credit::Choices) {
            state.credit = Credit::Base;
            state.screen->choices.Destroy();
        } else {
            state.credit = Credit::None;
            state.screen->base.Destroy();
        }
    };
    platform::RunWithRuntimeCleanup(releaseOne, ReleaseStage, payload);
}
void OnlineEALoginScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    screen->base.Initialize(state.setup);
    state.credit = Credit::Base;
    auto* const fields = View(screen);
    const char* const package = fields->base.packageName;
    fields->base.table = NFS_AT(rdata_0089DB64, 0x14);
    fields->confirmationDialog = nullptr;
    fields->unk_30 = 0;
    fields->exitConfirmed = 0;
    screen->choices.Initialize(package, Empty(), Empty(), 1, 1, 0, 1);
    state.credit = Credit::Choices;
    screen->HideUnavailableChoices();
    screen->ResetLobbyMenu();
    screen->ResetLoginState();
    state.credit = Credit::None;
}
OnlineEALoginScreen* OnlineEALoginScreen::Initialize(void* setup) {
    Lifetime state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseStage, &state);
    return this;
}
void OnlineEALoginScreen::HideUnavailableChoices() {
    if (static_cast<unsigned char>(init::BuildIdentity::IsNorthAmericaWord()) != 0) return;
    const auto hide = [this](unsigned key) {
        const char* const package = Package(this);
        void* found = nullptr;
        if (package != nullptr) {
            void* const owner = LookupName(Engine(), package);
            if (owner != nullptr) found = FindByMatcher(owner, reinterpret_cast<const void*>(key));
        }
        MarkSubtree(found);
    };
    hide(0xbe3c17b7u);
    hide(0xca8ca439u);
}
void OnlineEALoginScreen::ResetLoginState() {
    if (At<int>(Settings(), 0x19c) > 1) {
        net::NetworkLinkRuntime::StopLobbyServices();
        net::OnlineManager::StopSession(reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)), 0);
        Push_56e300(ProfileNames(), reinterpret_cast<void*>(1u));
    }
    CopyName<0xc0, 0x84>(ProfileNames(), Empty());
    auto* const state = static_cast<volatile LoginFlowState*>(LoginState());
    state->flags_08_11[0] = 0;
    state->flags_08_11[1] = 0;
    state->flags_08_11[2] = 0;
    state->flags_08_11[4] = 0;
    state->flags_08_11[5] = 0;
    state->flags_08_11[7] = 0;
    state->flags_08_11[6] = 0;
    state->flags_08_11[8] = 0;
    state->flags_08_11[9] = 0;
    state->selectedAction = 0xffffffffu;
}
void OnlineEALoginScreen::DestroyBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    View(state.screen)->base.table = NFS_AT(rdata_0089DB64, 0x14);
    state.credit = Credit::Choices;
    state.screen->CloseConfirmation();
    state.credit = Credit::Base;
    state.screen->choices.Destroy();
    state.credit = Credit::None;
    state.screen->base.Destroy();
}
void OnlineEALoginScreen::Destroy() {
    Lifetime state{this, nullptr};
    platform::RunWithRuntimeCleanup(DestroyBody, ReleaseStage, &state);
}
OnlineEALoginScreen* OnlineEALoginScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) memory::runtime::Release(this);
    return this;
}
struct OnlineEALoginScreen::Allocation {
    void* const volatile* setup;
    OnlineEALoginScreen* block = nullptr;
    OnlineEALoginScreen* result = nullptr;
    bool armed = false;
};
void OnlineEALoginScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<OnlineEALoginScreen*>(memory::runtime::Allocate(sizeof(OnlineEALoginScreen)));
    state.armed = true;
    if (state.block != nullptr) state.result = state.block->Initialize(*state.setup);
    state.armed = false;
}
void OnlineEALoginScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.armed) {
        state.armed = false;
        // Existing placement-delete boundary; descriptor/zero are native metadata.
        ::nfs::memory::runtime::Release(state.block);
    }
}
OnlineEALoginScreen* OnlineEALoginScreen::Create(void* const volatile& setup) {
    Allocation state{&setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
} // namespace nfs::frontend
