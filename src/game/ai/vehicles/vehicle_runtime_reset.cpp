#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/ai/vehicles/aivehicle.h"

#include "core/field.h"
#include "core/hook.h"
#include "game/stl/legacy/cominterfaceprefix.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}

namespace nfs::ai {

void* AIVehicle::FindRuntimeFeature(unsigned key) {
    // Each lookup observes the holder again after the preceding callback.
    return stl::SortedFindValue8(
        static_cast<stl::COMInterfacePrefix*>(field_34)->list, key);
}

// Whole native 0x414CE0 operation; no floating-point values are computed.
void AIVehicle::ResetRuntimeState() {
    field_d4 = FindRuntimeFeature(CodeAddress(0x00404010u));
    field_d8 = FindRuntimeFeature(CodeAddress(0x00404040u));
    field_dc = FindRuntimeFeature(CodeAddress(0x00404020u));
    field_e0 = FindRuntimeFeature(CodeAddress(0x00403f90u));

    void* const owned = pendingGoalAction;
    if (owned != nullptr) {
        using Delete = void* NFS_THISCALL(void*, unsigned);
        auto** const table = *static_cast<void***>(owned);
        reinterpret_cast<Delete*>(table[0])(owned, 1u);
        pendingGoalAction = nullptr;
    }

    currentGoalKey = *reinterpret_cast<const unsigned*>(NFS_AT(sharedNullGameKey));
    // Native clears the representation at +B0 with a DWORD store.
    StoreWord(this, offsetof(AIVehicle, respawnElapsed), 0u);
    field_b4 = 0;
    field_80 = 0;
    reverseOverrideWord = 0;
    field_98 = 0;
    field_9c = 0;
    field_a6 = 0;
    field_a7 = 0;
    field_a8 = 0;
    field_a4 = 0xffffu;
}

void NFS_THISCALL AIVehicle::ResetRuntimeStateNative(AIVehicle* self) {
    self->ResetRuntimeState();
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00414ce0, nfs::ai::AIVehicle::ResetRuntimeStateNative);
NFS_DIAGNOSTIC_CODE(0x00414ce0, nfs::ai::AIVehicle::ResetRuntimeStateNative);
