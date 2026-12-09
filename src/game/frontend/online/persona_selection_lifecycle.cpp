#include "game/frontend/screens/owned_dialog_session.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/online/persona_selection_detail.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
using namespace persona_detail;
struct PersonaSelectionScreen::Construction {
    PersonaSelectionScreen* screen;
    void* setup;
    volatile bool baseArmed = false;
};
void PersonaSelectionScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.baseArmed) {
        state.baseArmed = false;
        state.screen->menu.Destroy();
    }
}
void PersonaSelectionScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    state.screen->menu.Initialize(state.setup);
    state.baseArmed = true;
    static_cast<volatile PersonaSelectionScreen*>(state.screen)->menu.table = NFS_AT(rdata_0089DBA0);
    auto* const screen = View(state.screen);
    screen->request = nullptr;
    screen->naming = 0;
    screen->selectionPending = 0;
    screen->menu.pageNavigation = 0;
    auto* const directory = PersonaDirectory::Borrow(net::OnceObject_794790());
    if (static_cast<volatile PersonaDirectory*>(directory)->count == 0)
        net::Load_78b3f0(net::OnceObject_794790());
    state.screen->BuildPersonaRows();
    state.baseArmed = false;
}
PersonaSelectionScreen* PersonaSelectionScreen::Initialize(void* setup) {
    Construction state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseBase, &state);
    return this;
}
void PersonaSelectionScreen::DestroyBody(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const screen = View(state.screen);
    screen->menu.table = NFS_AT(rdata_0089DBA0);
    void* const request = screen->request;
    state.baseArmed = true;
    if (request != nullptr) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(request);
        screen->request = nullptr;
    }
    state.baseArmed = false;
    state.screen->menu.Destroy();
}
void PersonaSelectionScreen::Destroy() {
    Construction state{this, nullptr};
    platform::RunWithRuntimeCleanup(DestroyBody, ReleaseBase, &state);
}
PersonaSelectionScreen* PersonaSelectionScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0)
        memory::runtime::Release(this);
    return this;
}
struct PersonaSelectionScreen::Allocation {
    void* const volatile* setup;
    PersonaSelectionScreen* result = nullptr;
    volatile bool armed = false;
};
void PersonaSelectionScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.result = static_cast<PersonaSelectionScreen*>(memory::runtime::Allocate(0x134));
    state.armed = true;
    if (state.result != nullptr) state.result->Initialize(*state.setup);
    state.armed = false;
}
void PersonaSelectionScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.result);
    }
}
PersonaSelectionScreen* PersonaSelectionScreen::Create(void* const volatile& setup) {
    Allocation state{&setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
}  // namespace nfs::frontend
