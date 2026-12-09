#pragma once

#include "game/sim/registered_interface.h"

namespace nfs::sim {
// Borrowed controls registration, embedded in LocalPlayer at +0x4c.
struct __attribute__((may_alias)) PlayerControls {
    unsigned volatile table;
    void* volatile registry;

    void* Release();
    static void NFS_THISCALL ReleaseStorage(void* storage);
    void PauseFeedbackForSimulation();
    void ClearVehicleInputIfLocal();
    static void PauseFeedbackStorage(void* storage);
    static void ClearVehicleInputStorage(void* storage);
};
static_assert(sizeof(PlayerControls) == sizeof(RegisteredInterface));
static_assert(offsetof(PlayerControls, registry) == 4);
}  // namespace nfs::sim
