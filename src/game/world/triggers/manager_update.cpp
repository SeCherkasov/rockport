#include "game/car/physics/vehicle_registries.h"
#include "game/containers/ordered_tree_cursor.h"
#include "game/world/triggers/wtriggermanager.h"
#include "game/world/triggers/wtrigger.h"
#include "game/world/triggers/pending_exit.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* FindPairByKey_5d51f0(const void*, const void*, unsigned);
}
namespace nfs::world {

namespace {
using PendingExit = pending_exit::Node;
using PendingExitTree = pending_exit::Tree;
struct __attribute__((may_alias)) BodyTable {
    void* unknown00[2];
    using IsSimple = unsigned char NFS_THISCALL(void*);
    IsSimple* isSimple;
};
struct __attribute__((may_alias)) VehicleTable {
    void* unknown00[21];
    using Body = void* NFS_THISCALL(void*);
    Body* body;
};
static_assert(offsetof(BodyTable, isSimple) == 8);
static_assert(offsetof(VehicleTable, body) == 0x54);

template<class T> T ReadGlobal(unsigned address) {
    return *reinterpret_cast<T const volatile*>(address);
}
unsigned ReadStep(const unsigned& stepBits) {
    return static_cast<const volatile unsigned&>(stepBits);
}
bool IsSimple(void* body) {
    const auto* table = *reinterpret_cast<const BodyTable* const volatile*>(body);
    return table->isSimple(body) != 0u;
}
PendingExitTree* CurrentTree(WTriggerManager* manager) {
    return static_cast<PendingExitTree*>(
        static_cast<volatile WTriggerManager*>(Opaque(manager))->pendingExits);
}
void* FindBody(unsigned handle) {
    if (handle == 0u) return nullptr;
    // Count is captured before the table pointer, as at 781d07..781d13.
    const unsigned count = ReadGlobal<unsigned>(NFS_AT(bss_0092FEB0, 0xcu));
    const unsigned first = ReadGlobal<unsigned>(NFS_AT(bss_0092FEB0, 4u));
    void* const found = stl::FindPairByKey_5d51f0(
        reinterpret_cast<void*>(first),
        reinterpret_cast<void*>(first + count * 8u), handle);
    if (found == nullptr) return nullptr;
    void* const vehicle = *reinterpret_cast<void* const volatile*>(
        static_cast<unsigned char*>(found) + 4u);
    if (vehicle == nullptr) return nullptr;
    const auto* table = *reinterpret_cast<const VehicleTable* const volatile*>(vehicle);
    return table->body(vehicle);
}
void EraseExit(PendingExitTree* tree, void** result, PendingExit* node) {
    // Existing Node18Stl erase boundary: TC2, iterator out parameter, RET8.
    using Erase = void NFS_THISCALL(void*, void**, void*);
    CodeAt<Erase>(0x00780330u)(tree, result, node);
}

// Keep the encoded step out of x87 while selecting a collision provider.
// Separate call boundaries preserve the original DWORD argument transport.
__attribute__((noinline)) bool CheckRigidBodyEncoded(
        WTriggerManager* manager, void* body, void* trigger, unsigned step) {
    return WTriggerManager::CheckRigidBody(
        manager, body, trigger, __builtin_bit_cast(float, step));
}
__attribute__((noinline)) bool CheckSimpleBodyEncoded(
        WTriggerManager* manager, void* body, void* trigger, unsigned step) {
    return WTriggerManager::CheckSimpleBody(
        manager, body, trigger, __builtin_bit_cast(float, step));
}

}  // namespace

void WTriggerManager::UpdateEncoded(unsigned stepBits) {
    UpdateArgument(stepBits);
}

void WTriggerManager::UpdateArgument(const unsigned& stepBits) {
    static_cast<volatile WTriggerManager*>(Opaque(this))->updatePhase = 1;
    ProcessBodies(stepBits);
    void* const initialTree = CurrentTree(this);
    static_cast<volatile WTriggerManager*>(Opaque(this))->updatePhase = 2;
    ProcessPendingExits(stepBits, initialTree);
}

void WTriggerManager::ProcessBodies(const unsigned& stepBits) {
    const unsigned count = ReadGlobal<unsigned>(NFS_AT(triggerBodyRegistry, 0xcu));
    unsigned cursor = ReadGlobal<unsigned>(NFS_AT(triggerBodyRegistry, 4u));
    const unsigned end = cursor + count * 4u;
    for (; cursor != end; cursor += 4u) {
        void* const body = ReadGlobal<void*>(cursor);
        if (IsSimple(body))
            ProcessSimpleBody(this, body, __builtin_bit_cast(float, ReadStep(stepBits)));
        else
            ProcessRigidBody(this, body, __builtin_bit_cast(float, ReadStep(stepBits)));
    }
}

void WTriggerManager::ProcessPendingExits(const unsigned& stepBits,
                                         void* initialTree) {
    PendingExit* const head = static_cast<PendingExitTree*>(initialTree)->head;
    PendingExit* node = head->left;
    if (node == head) return;
    for (;;) {
        void* const body = FindBody(node->handle);
        if (body != nullptr) {
            const bool simple = IsSimple(body);
            const unsigned step = ReadStep(stepBits);
            void* const trigger = node->trigger;
            const bool hit = simple
                ? CheckSimpleBodyEncoded(this, body, trigger, step)
                : CheckRigidBodyEncoded(this, body, trigger, step);
            if (hit) {
                void* iterator = node;
                reinterpret_cast<::nfs::containers::OrderedTreeCursor*>(&iterator)->Next(
                    ::nfs::containers::OrderedTreeNilByte::Byte15);
                node = static_cast<PendingExit*>(iterator);
                if (node == CurrentTree(this)->head) return;
                continue;
            }
            const unsigned handle = node->handle;
            void* const currentTrigger = node->trigger;
            WTrigger::FireEvents(static_cast<WTrigger*>(currentTrigger), handle);
        }
        // Keep the successor across erase, which may replace the manager's set.
        PendingExit* const next = node->Successor();
        void* erased = node;
        EraseExit(CurrentTree(this), &erased, node);
        node = next;
        if (node == CurrentTree(this)->head) return;
        // 781de1 and 781def each reload the current tree/head.
        if (node == CurrentTree(this)->head) return;
    }
}

struct TriggerManagerEntries {
    static void Update(WTriggerManager* manager, const unsigned& stepBits) {
        manager->UpdateArgument(stepBits);
    }
};

// TC1: keep the real E+4 cell, reloaded after callbacks throughout the pass.
__attribute__((naked)) void NFS_THISCALL Update_781c90(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&TriggerManagerEntries::Update));
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00781c90, nfs::world::Update_781c90);
NFS_DIAGNOSTIC_CODE(0x00781c90, nfs::world::Update_781c90);
