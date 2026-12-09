#include "game/frontend/online/account_registration_detail.h"

namespace nfs::frontend {
using namespace account_registration_detail;

struct OnlineAccountRegistrationScreen::Lifetime {
    OnlineAccountRegistrationScreen* screen;
    void* setup;
    volatile bool baseCredited = false;
};
void OnlineAccountRegistrationScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.baseCredited) {
        state.baseCredited = false;
        state.screen->menu.Destroy();
    }
}
void OnlineAccountRegistrationScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    screen->menu.Initialize(state.setup);
    At<unsigned>(screen) = NFS_AT(rdata_0089DC58);
    auto* const live = static_cast<volatile OnlineAccountRegistrationScreen*>(screen);
    live->userNameRow = 0;
    live->emailRow = 0;
    const unsigned char existingAccount = At<unsigned char>(Pointer(NFS_AT(bss_0091CA6C)));
    state.baseCredited = true;
    if (existingAccount == 0 &&
        At<unsigned char>(Pointer(NFS_AT(bss_0091CA6D))) == 0) {
        ClearWithHandle(Fields());
    }
    // The record is refreshed before clearing the retry byte.
    volatile unsigned record = reinterpret_cast<unsigned>(Fields());
    At<unsigned char>(Pointer(NFS_AT(bss_0091CA6D))) = 0;
    screen->BuildRows(&record);
    state.baseCredited = false;
}
OnlineAccountRegistrationScreen* OnlineAccountRegistrationScreen::Initialize(void* setup) {
    Lifetime state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseBase, &state);
    return this;
}
void OnlineAccountRegistrationScreen::Destroy() {
    At<unsigned>(this) = NFS_AT(rdata_0089DC58);
    menu.Destroy();
}
OnlineAccountRegistrationScreen* OnlineAccountRegistrationScreen::Delete(
    const volatile unsigned char* flags) {
    Destroy();
    if ((*flags & 1u) != 0) {
        memory::runtime::Release(this);
    }
    return this;
}

struct OnlineAccountRegistrationScreen::Allocation {
    const volatile unsigned& setup;
    OnlineAccountRegistrationScreen* block = nullptr;
    OnlineAccountRegistrationScreen* result = nullptr;
    volatile bool credited = false;
};
void OnlineAccountRegistrationScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<OnlineAccountRegistrationScreen*>(memory::runtime::Allocate(0x12c));
    state.credited = true;
    if (state.block != nullptr) {
        state.result = state.block->Initialize(Pointer(state.setup));
    }
    state.credited = false;
}
void OnlineAccountRegistrationScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.credited) {
        state.credited = false;
        memory::runtime::Release(state.block);
    }
}
OnlineAccountRegistrationScreen* OnlineAccountRegistrationScreen::Create(
    const volatile unsigned& setup) {
    Allocation state{setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
}  // namespace nfs::frontend
