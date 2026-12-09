#include "game/containers/intrusive_list_disposal.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/frontend/garage/customization_state_detail.h"

namespace nfs::frontend {
using namespace customization_state;

struct CarCustomizeManager::StateLifetime {
    CarCustomizeManager* owner;
    bool handleCredit = false;
};

void CarCustomizeManager::ReleaseStateHandle(void* payload) {
    auto& state = *static_cast<StateLifetime*>(payload);
    if (!state.handleCredit)
        return;
    state.handleCredit = false;
    // Native ctor/dtor funclets 8832A0/8832C0 use the accepted release relay.
    ::nfs::attrib::HandleRelease(Vehicle(state.owner));
}

void CarCustomizeManager::ConstructState(void* payload) {
    auto& state = *static_cast<StateLifetime*>(payload);
    auto* const self = state.owner;
    // The pvehicle binding specialization is retained at its proved ABI boundary.
    using BindVehicle = void* NFS_THISCALL(void*, void*, unsigned, void*);
    CodeAt<BindVehicle>(0x004ab1c0u)(Vehicle(self), nullptr, 0, nullptr);
    state.handleCredit = true;
    Reset_581c20(Record(self));
    void* const anchor = &self->field_1b4;
    View(self)->field_1b4 = anchor;
    View(self)->field_1b8 = anchor;
    state.handleCredit = false;
}

CarCustomizeManager* CarCustomizeManager::InitializeState() {
    StateLifetime state{this};
    platform::RunWithRuntimeCleanup(ConstructState, ReleaseStateHandle, &state);
    return this;
}

void CarCustomizeManager::DestroyStateBody(void* payload) {
    auto& state = *static_cast<StateLifetime*>(payload);
    state.handleCredit = true;
    reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(&state.owner->field_1b4)->Clear();
    state.handleCredit = false;
    Vehicle(state.owner)->Release();
}

void CarCustomizeManager::DestroyState() {
    StateLifetime state{this};
    platform::RunWithRuntimeCleanup(DestroyStateBody, ReleaseStateHandle, &state);
}

} // namespace nfs::frontend
