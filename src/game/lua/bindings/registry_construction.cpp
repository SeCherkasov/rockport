#include "game/attrib/database/current_database.h"
#include "game/containers/ordered_tree_sentinels.h"
#include "game/lua/bindings/registry_lifecycle.h"

#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
void* NFS_THISCALL DatabaseFindClass(void* database, unsigned classKey);
}

namespace nfs::lua {
namespace {

struct BindingConstruction {
    BindingRegistry* registry;
    volatile int stage;
};

struct BindingSentinel {
    containers::OrderedTreeLinks links;
    unsigned char unk_0c[0x0c];
    unsigned char color;
    volatile unsigned char nil;
    unsigned char padding[2];
};
static_assert(sizeof(BindingSentinel) == 0x1c);
static_assert(offsetof(BindingSentinel, nil) == 0x19);

// Native passes the map in ECX to this zero-stack-argument allocator.
// Keep that register without inventing a thiscall allocator declaration.
__attribute__((naked, noinline)) void* AllocateSentinel(
        containers::OrderedTreeStorage*) {
    asm volatile("movl 4(%%esp), %%ecx\n\tjmp %c0"
        : : "i"(&::nfs::containers::AllocateSentinel_60cd30) : "memory");
}

// At 61F71B the class key is already pending when 61F720 arms the tree.
// DatabaseFindClass is thiscall/ret4; only our two input words stay caller-owned.
__attribute__((naked, noinline)) void* FindClassAndArm(void*, volatile int*) {
    asm volatile(
        "movl 4(%%esp), %%ecx\n\t"
        "movl 8(%%esp), %%edx\n\t"
        "pushl $0x5cea9d46\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "movl $0,(%%edx)\n\t"
        "call %c0\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret"
        : : "i"(&::nfs::attrib::DatabaseFindClass) : "memory");
}

void Disarm(BindingConstruction& construction) {
    construction.stage = -1;
    asm volatile("" ::: "memory");
}

void ReleaseFailedTree(void* payload) {
    auto& construction = *static_cast<BindingConstruction*>(payload);
    if (construction.stage >= 0) {
        Disarm(construction);
        // Own funclet 876A80 uses owner+4 and action61F130. Accepted Clear
        // operates on that same map and preserves its range/fresh-head order.
        construction.registry->Clear();
    }
}

void ConstructBindingRegistry(void* payload) {
    auto& construction = *static_cast<BindingConstruction*>(payload);
    auto& registry = *construction.registry;
    auto* const allocation = static_cast<containers::OrderedTreeLinks*>(
        AllocateSentinel(&registry.procedures));
    registry.procedures.head = allocation;
    reinterpret_cast<BindingSentinel*>(allocation)->nil = 1;
    auto* head = registry.procedures.head;
    head->parent = head;
    head = registry.procedures.head;
    head->left = head;
    head = registry.procedures.head;
    head->right = head;
    registry.procedures.size = 0;
    void* const database = static_cast<attrib::Database* volatile&>(::nfs::attrib::CurrentDatabase());
    registry.attributeClass = FindClassAndArm(database, &construction.stage);
    registry.Populate();
    Disarm(construction);
}

}  // namespace

BindingRegistry* BindingRegistry::Initialize() {
    BindingConstruction construction{this, -1};
    platform::RunWithRuntimeCleanup(ConstructBindingRegistry, ReleaseFailedTree,
                                    &construction);
    return this;
}

}  // namespace nfs::lua
