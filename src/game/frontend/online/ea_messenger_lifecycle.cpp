#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/online/online_contact_ui_state.h"
#include "game/time/published_clock_ticks.h"
#include "game/net/accounts/persona_record_cache.h"
#include "game/net/sessions/request_completion_session.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/online/ea_messenger.h"
#include "game/frontend/screens/option_row_presentation.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* SingletonAt9b4c08();
void* NFS_THISCALL LookupName(void*, const char*);

}
namespace nfs::sweep13 { void* GetSingleton_79bac0(); }

namespace nfs::frontend {
namespace {
template<class T> T& At(void* object, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
}

struct OnlineEAMessenger::Lifetime {
    OnlineEAMessenger* screen;
    void* setup;
    int credit;
};

void OnlineEAMessenger::ReleaseStage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    switch (state.credit--) {
    case 2: state.screen->rowText.Destroy(); break;
    case 1: state.screen->roster.Destroy(); break;
    case 0: state.screen->base.Destroy(); break;
    }
}

void OnlineEAMessenger::Unwind(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    while (state.credit >= 0)
        platform::RunWithRuntimeCleanup(ReleaseStage, Unwind, &state);
}

void OnlineEAMessenger::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    OnlineEAMessenger* const screen = state.screen;
    auto* const fields = static_cast<volatile OnlineEAMessenger*>(screen);
    screen->base.Initialize(state.setup);
    state.credit = 0;
    const char* const package = fields->base.packageName;
    fields->base.table = NFS_AT(rdata_0089E134, 0x18);
    fields->pendingDialog = nullptr;
    fields->unk_30 = 0;
    fields->returnPending = 0;
    fields->recordCount = 0;
    fields->unk_3c = 0;
    fields->searchDialogOpen = 0;
    const char* const region = reinterpret_cast<const char*>(NFS_AT(rdata_0089E8AC));
    screen->roster.Initialize(package, region, region, 1, 1, 0, 0);
    state.credit = 1;
    fields->hasMail = 0;
    fields->category = 0;
    fields->recordCursor = 0;
    fields->visibleCount = 0;
    fields->firstRecord = 0;
    fields->shownOnReturn = 0;
    fields->hasChallenge = 0;
    screen->rowText.Initialize();
    fields->refreshPending = 0;
    fields->refreshTick = 0;
    fields->onlineChallengeCount = 0;
    Global<unsigned>(NFS_AT(bss_0091CC24)) = Global<unsigned>(NFS_AT(publishedWallClockTicks));
    state.credit = 2;
    reinterpret_cast<OptionRowPresentation*>(screen)->ClearNamesAndResetStatus();
    screen->CountOnline();
    screen->BuildRows();
    unsigned announce = 1;
    screen->RebuildRoster(announce);
    fields->refreshTick = Global<int>(NFS_AT(publishedWallClockTicks));
    if (LookupName(Global<void*>(NFS_AT(publishedFrontendController)), Global<const char*>(NFS_AT(data_008F32B0))) != nullptr) {
        net::PersonaRecordCache::BeginSessionChanges(sweep13::GetSingleton_79bac0());
    }
    fields->roster.unk_ac = 1;
    state.credit = -1;
}

OnlineEAMessenger* OnlineEAMessenger::Initialize(void* setup) {
    Lifetime state{this, setup, -1};
    platform::RunWithRuntimeCleanup(ConstructBody, Unwind, &state);
    return this;
}

void OnlineEAMessenger::DestroyBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    OnlineEAMessenger* const screen = state.screen;
    auto* const fields = static_cast<volatile OnlineEAMessenger*>(screen);
    fields->base.table = NFS_AT(rdata_0089E134, 0x18);
    state.credit = 2;
    // Preserve the live tree's borrowed completion-context cancellation.
    void* const service = SingletonAt9b4c08();
    void* const session = At<unsigned>(service, 0xfc) == 1 ? At<void*>(service, 0xf8) : nullptr;
    if (session != nullptr && At<void*>(session, 0x28) == screen) {
        At<void*>(session, 0x2c) = nullptr;
        At<void*>(session, 0x28) = nullptr;
    }
    if (At<unsigned>(SingletonAt9b4c08(), 0xfc) == 1) {
        net::RequestCompletionSession::ClearSecondaryRecordWords(
            static_cast<net::RequestCompletionSession*>(At<void*>(SingletonAt9b4c08(), 0xf8)));
    }
    void* const dialog = fields->pendingDialog;
    if (dialog != nullptr) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(dialog);
        fields->pendingDialog = nullptr;
    }
    Global<unsigned char>(NFS_AT(bss_0091D260)) = 0;
    fields->base.field_c = 1;
    const char* const package = Global<const char*>(NFS_AT(data_008F32B0));
    void* const stack = Global<void*>(NFS_AT(publishedFrontendController));
    static_cast<volatile unsigned&>(::nfs::frontend::OnlineContactUiState::RefreshPending()) = 1;
    if (LookupName(stack, package) != nullptr) {
        using EndChanges = void NFS_THISCALL(void*);
        ::nfs::net::PersonaRecordCache::FinishSessionChanges(sweep13::GetSingleton_79bac0());
    }
    state.credit = 1;
    screen->rowText.Destroy();
    state.credit = 0;
    screen->roster.Destroy();
    state.credit = -1;
    screen->base.Destroy();
}

void OnlineEAMessenger::Destroy() {
    Lifetime state{this, nullptr, -1};
    platform::RunWithRuntimeCleanup(DestroyBody, Unwind, &state);
}

OnlineEAMessenger* OnlineEAMessenger::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) memory::runtime::Release(this);
    return this;
}

struct OnlineEAMessenger::Factory {
    void* const volatile* setup;
    OnlineEAMessenger* allocation;
    OnlineEAMessenger* result;
    bool credited;
};
void OnlineEAMessenger::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Factory*>(payload);
    if (state.credited) {
        state.credited = false;
        ::nfs::memory::runtime::Release(state.allocation);
    }
}
void OnlineEAMessenger::CreateBody(void* payload) {
    auto& state = *static_cast<Factory*>(payload);
    state.allocation = static_cast<OnlineEAMessenger*>(memory::runtime::Allocate(sizeof(OnlineEAMessenger)));
    state.credited = true;
    state.result = state.allocation != nullptr ? state.allocation->Initialize(*state.setup) : nullptr;
    state.credited = false;
}
OnlineEAMessenger* OnlineEAMessenger::Create(void* const volatile& setup) {
    Factory state{&setup, nullptr, nullptr, false};
    platform::RunWithRuntimeCleanup(CreateBody, ReleaseAllocation, &state);
    return state.result;
}
} // namespace nfs::frontend
