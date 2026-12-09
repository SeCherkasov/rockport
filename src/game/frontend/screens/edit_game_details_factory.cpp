#include "game/frontend/screens/edit_game_details.h"

#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {

// Allocation credit is independent of Initialize's existing base/list credits.
struct EditGameDetails::Allocation {
    void* const volatile* setup;
    EditGameDetails* volatile screen = nullptr;
    EditGameDetails* result = nullptr;
    volatile bool credited = false;
};

void EditGameDetails::ConstructAllocation(void* payload) {
    auto& allocation = *static_cast<Allocation*>(payload);
    auto* const screen = static_cast<EditGameDetails*>(
        memory::runtime::Allocate(0x120));
    allocation.screen = screen;
    allocation.credited = true;
    if (screen != nullptr) {
        // Native5568C2 reads original S4 after allocation, credit and null gate.
        void* const setup = *allocation.setup;
        allocation.result = screen->Initialize(setup);
    }
    allocation.credited = false;
}

void EditGameDetails::ReleaseAllocation(void* payload) {
    auto& allocation = *static_cast<Allocation*>(payload);
    if (allocation.credited) {
        allocation.credited = false;
        // Own native action870B70 releases only the allocated block via652B40.
        memory::runtime::Release(allocation.screen);
    }
}

EditGameDetails* EditGameDetails::CreateBorrowed(void* const volatile* setup) {
    Allocation allocation{setup};
    platform::RunWithRuntimeCleanup(ConstructAllocation, ReleaseAllocation, &allocation);
    return allocation.result;
}

// 0x556890..0x5568EE: cdecl1, full constructor pointer reply, caller cleanup.
EditGameDetails* EditGameDetails::Create(void* setup) {
    // Borrow the argument home; its incoming-cell identity is an emitted gate.
    return CreateBorrowed(reinterpret_cast<void* const volatile*>(&setup));
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00556890, nfs::frontend::EditGameDetails::Create);
NFS_DIAGNOSTIC_CODE(0x00556890, nfs::frontend::EditGameDetails::Create);
