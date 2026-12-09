#include "game/sim/interface_registry.h"
#include "game/input/player/player_interface.h"
#include "game/input/player/player_interface_registry.h"
#include "game/sim/registered_interface.h"

#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/input/original_data/objects.h"
#include "core/original_data/shared/numeric_primitives.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {
namespace {

struct Construction {
    PlayerInterface* player;
    void* registry;
    volatile bool armed = false;
};

void ReleaseRegistration(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.armed) {
        state.armed = false;
        reinterpret_cast<sim::RegisteredInterface*>(state.player)->Release();
    }
}

void ConstructInterface(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const fields = static_cast<volatile PlayerInterface*>(state.player);
    fields->table = ::nfs::shared::BaseInterfaceTableAddress();
    fields->registrationList = state.registry;
    static_cast<sim::InterfaceRegistry*>(state.registry)->Insert(
        CodeAddress(0x00403f80u), state.player);
    state.armed = true;
    PlayerInterfaceRegistry::RegisterMember(&state.player->member);
    fields->table = NFS_AT(rdata_008AC12C);
    state.armed = false;
}
}  // namespace

void PlayerInterface::Initialize(void* registry) {
    Construction state{this, registry};
    platform::RunWithRuntimeCleanup(
        ConstructInterface, ReleaseRegistration, &state);
}

void PlayerInterface::Destroy() {
    auto* const fields = static_cast<volatile PlayerInterface*>(this);
    fields->table = NFS_AT(rdata_008AC12C);
    PlayerInterfaceRegistry::UnregisterMember(&member);
    void* const list = fields->registrationList;
    fields->table = ::nfs::shared::BaseInterfaceTableAddress();
    static_cast<sim::InterfaceRegistry*>(list)->Remove(this);
}

}  // namespace nfs::input
