#include "game/sim/interface_index_storage.h"
#include "game/sim/interface_registry.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/sim/player/player_controls.h"

#include "core/hook.h"
#include "game/input/devices/action_device.h"
#include "game/input/player/player_input.h"
#include "game/sim/interface_index.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"

namespace nfs::sim {
namespace {
// This prefix describes virtual dispatch, not a concrete LocalPlayer table.
struct __attribute__((may_alias)) PlayerPauseTable {
    void* unknown00;
    using Owner = RegisteredInterface* NFS_THISCALL(PlayerControls*);
    Owner* owner;
    using IsLocal = unsigned char NFS_THISCALL(PlayerControls*);
    IsLocal* isLocal;
    void* unknown0c[11];
    using Feedback = input::ActionDeviceInterface* NFS_THISCALL(PlayerControls*);
    Feedback* feedback;
};
struct __attribute__((may_alias)) InputControlsPauseTable {
    void* unknown00;
    using Clear = void NFS_THISCALL(input::PlayerControls*);
    Clear* clear;
};
static_assert(offsetof(PlayerPauseTable, owner) == 4);
static_assert(offsetof(PlayerPauseTable, isLocal) == 8);
static_assert(offsetof(PlayerPauseTable, feedback) == 0x38);
static_assert(offsetof(InputControlsPauseTable, clear) == 4);
}  // namespace

void PlayerControls::PauseFeedbackForSimulation() {
    const auto* const callbacks =
        reinterpret_cast<const volatile PlayerPauseTable*>(table);
    input::ActionDeviceInterface* const feedback = callbacks->feedback(this);
    if (feedback != nullptr) feedback->PauseForSimulation();
}

void PlayerControls::ClearVehicleInputIfLocal() {
    const auto* const initial =
        reinterpret_cast<const volatile PlayerPauseTable*>(table);
    if (initial->isLocal(this) == 0u) return;
    const auto* const current =
        reinterpret_cast<const volatile PlayerPauseTable*>(table);
    RegisteredInterface* const owner = current->owner(this);
    auto* const controls = static_cast<input::PlayerControls*>(
        static_cast<InterfaceRegistry*>(owner->registry)->Find(
            CodeAddress(0x00403f90u)));
    if (controls != nullptr) {
        const unsigned address =
            static_cast<volatile input::PlayerControls*>(controls)->table;
        const auto* const callbacks =
            reinterpret_cast<const volatile InputControlsPauseTable*>(address);
        callbacks->clear(controls);
    }
}

void PlayerControls::PauseFeedbackStorage(void* storage) {
    static_cast<PlayerControls*>(storage)->PauseFeedbackForSimulation();
}
void PlayerControls::ClearVehicleInputStorage(void* storage) {
    if (storage != nullptr)
        static_cast<PlayerControls*>(storage)->ClearVehicleInputIfLocal();
}

void* PlayerControls::Release() {
    table = NFS_AT(rdata_008B0798);
    const unsigned inner = reinterpret_cast<unsigned>(this) + 8u;
    for (unsigned index = 0; index < 3u; ++index) {
        const unsigned object = inner != 0u ? inner - 8u : 0u;
        InterfaceIndex::At(
            reinterpret_cast<void*>(::nfs::sim::RegisteredInterfaceIndices::Address()), index).Remove(object);
    }
    void* const owner = registry;
    table = NFS_AT(sharedUnitAndBaseInterface, 4u);
    return static_cast<InterfaceRegistry*>(owner)->Remove(this);
}
void NFS_THISCALL PlayerControls::ReleaseStorage(void* storage) {
    static_cast<PlayerControls*>(storage)->Release();
}
}  // namespace nfs::sim

namespace nfs::input {
// CDECL1 compatibility entry: the original cell is consumed before callbacks.
void PauseFFB(void* object) {
    sim::PlayerControls::PauseFeedbackStorage(object);
}
}  // namespace nfs::input

NFS_BIND_CODE(0x006e8b20, nfs::input::PauseFFB);
NFS_DIAGNOSTIC_CODE(0x006e8b20, nfs::input::PauseFFB);
NFS_BIND_CODE(0x006f7c80, nfs::sim::PlayerControls::ReleaseStorage);
NFS_DIAGNOSTIC_CODE(0x006f7c80, nfs::sim::PlayerControls::ReleaseStorage);

NFS_BIND_CODE(0x006f7cf0,
    nfs::memory::DeleteOwnedStorage<0x006f7cf0, &nfs::sim::PlayerControls::ReleaseStorage>);
NFS_DIAGNOSTIC_CODE(0x006f7cf0,
    nfs::memory::DeleteOwnedStorage<0x006f7cf0, &nfs::sim::PlayerControls::ReleaseStorage>);
