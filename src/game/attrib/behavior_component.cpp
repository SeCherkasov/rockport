#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/attrib/behavior_component.h"
#include "core/hook.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sim {
void* NFS_THISCALL Sim_Object_Destruct(void*);
}

namespace nfs::attrib {
namespace {
void StoreTable(unsigned& slot, unsigned table) {
    *reinterpret_cast<volatile unsigned*>(&slot) = table;
}
void* ReadPointer(void* const* slot) {
    return *reinterpret_cast<void* const volatile*>(slot);
}
}  // namespace

struct BehaviorComponent::Construction {
    BehaviorComponent* component;
    void* description;
    void* kind;
    volatile bool baseConstructed = false;

    static void Build(void* payload) {
        auto& state = *static_cast<Construction*>(payload);
        BehaviorComponent* const component = state.component;
        Behavior::ConstructEntry(component, state.description, reinterpret_cast<unsigned>(state.kind));
        component->ownerInterface = nullptr;
        asm volatile("" : : : "memory");
        state.baseConstructed = true;
        void* owner = ReadPointer(&component->behavior.field_34);
        asm volatile("" : "+r"(owner) : : "memory");
        StoreTable(component->behavior.field_0, NFS_AT(rdata_008A9A24, 8u));
        StoreTable(component->behavior.field_8, NFS_AT(rdata_008A9A24));
        void* const registry = ReadPointer(reinterpret_cast<void* const*>(
            reinterpret_cast<unsigned>(owner) + 4u));
        component->ownerInterface = stl::SortedFindValue8(registry, CodeAddress(0x004040e0));
        state.baseConstructed = false;
    }
    static void Release(void* payload) {
        auto& state = *static_cast<Construction*>(payload);
        if (state.baseConstructed) {
            state.baseConstructed = false;
            Behavior::ReleaseBaseEntry(state.component);
        }
    }
};

void* BehaviorComponent::ConstructIncoming(void* storage, volatile unsigned* arguments) {
    unsigned kind = arguments[1];
    asm volatile("" : "+r"(kind) : : "memory");
    void* const description = reinterpret_cast<void*>(arguments[0]);
    auto* const component = static_cast<BehaviorComponent*>(storage);
    Construction state{component, description, reinterpret_cast<void*>(kind)};
    platform::RunWithRuntimeCleanup(Construction::Build, Construction::Release, &state);
    return component;
}
__attribute__((naked, noipa)) void* NFS_THISCALL BehaviorComponent::ConstructEntry(
    void*, void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 : : [run] "i"(&BehaviorComponent::ConstructIncoming) : "memory");
}
void* NFS_THISCALL Behavior::ReleaseBaseEntry(void* storage) {
    auto* const behavior = static_cast<Behavior*>(storage);
    StoreTable(behavior->field_0, NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorPrimaryTableOffset));
    StoreTable(behavior->field_8, NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorSecondaryTableOffset));
    return sim::Sim_Object_Destruct(storage);
}
}  // namespace nfs::attrib

NFS_BIND_CODE(0x00677480, nfs::attrib::BehaviorComponent::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x00677480, nfs::attrib::BehaviorComponent::ConstructEntry);
NFS_BIND_CODE(0x00414cc0, nfs::attrib::Behavior::ReleaseBaseEntry);
NFS_DIAGNOSTIC_CODE(0x00414cc0, nfs::attrib::Behavior::ReleaseBaseEntry);
