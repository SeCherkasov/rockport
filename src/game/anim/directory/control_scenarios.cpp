#include "game/anim/directory/control_scenarios.h"
#include "core/original_data/shared/objects.h"
#include "core/hook.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/memory/runtime_memory.h"

#include "core/original.h"
#include "game/anim/original_data/objects.h"

namespace nfs::anim {
namespace {

__attribute__((naked, noipa))
void NFS_THISCALL RestoreWorldScenarioDispatch(GenericNISControlScenario*) {
    asm volatile("movl $%c[table],(%%ecx)\n\tret"
                 : : [table] "i"(NFS_AT(rdata_00893544, 0x28)) : "memory");
}

}  // namespace

GenericNISControlScenario* GenericNISControlScenario::Initialize() {
    dispatchTable = reinterpret_cast<void*>(NFS_AT(rdata_0089386C, 0x10));
    return this;
}

void ControlScenarios::Clear() {
    using DeleteScenario = void* NFS_THISCALL(void*, unsigned);
    for (unsigned index = 0; index != 3; ++index) {
        void* const scenario = entries[index];
        if (scenario != nullptr) {
            void* const table = *static_cast<void* volatile*>(scenario);
            auto* const destroy = *static_cast<DeleteScenario* volatile*>(table);
            destroy(scenario, 1u);
        }
        entries[index] = nullptr;
    }
}

void ControlScenarios::Initialize() {
    // Native initialization only destroys old entries when slot two is occupied.
    if (entries[2] != nullptr) Clear();
    entries[0] = nullptr;
    entries[1] = nullptr;
    entries[2] = nullptr;

    void* const block = ::nfs::memory::runtime::Allocate(4u);
    auto* const scenario = static_cast<GenericNISControlScenario*>(block);
    entries[1] = scenario != nullptr ? scenario->Initialize() : nullptr;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x0044b9d0,
    nfs::memory::DeleteOwnedStorage<0x0044b9d0, &nfs::anim::RestoreWorldScenarioDispatch>);
NFS_DIAGNOSTIC_CODE(0x0044b9d0,
    nfs::memory::DeleteOwnedStorage<0x0044b9d0, &nfs::anim::RestoreWorldScenarioDispatch>);
