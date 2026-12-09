#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/attrib/behavior_component.h"
#include "game/car/render/draw_vehicle_resources.h"
#include "core/hook.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/object.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl { void NFS_THISCALL ElementFree_6b8db0(void*); }

namespace nfs::car {
namespace {
template<class T> T Held(T value) {
    asm volatile("" : "+r"(value) : : "memory");
    return value;
}
struct __attribute__((may_alias)) PartNode {
    PartNode* volatile next;
    PartNode* volatile previous;
    void* volatile part;
};
static_assert(sizeof(PartNode) == 0xc);
static_assert(offsetof(PartNode, part) == 8);
using Delete = void NFS_THISCALL(void*, unsigned);
void DeleteOwned(void* object) {
    if (object) {
        void* const table = *static_cast<void* volatile*>(object);
        auto* const entry = *static_cast<Delete* volatile*>(table);
        entry(object, 1);
    }
}
PartNode* PartHead(const DrawVehicleResources& owner) {
    return reinterpret_cast<PartNode*>(owner.parts.head);
}
}  // namespace

struct DrawVehicleRelease {
    DrawVehicleResources* owner;
    volatile int credit = -1;
};

void DrawVehicleResources::InstallReleaseTables() {
    objectTable = NFS_AT(rdata_008AD488, 0xa4);
    behaviorTable = NFS_AT(rdata_008AD488, 0x9c);
    ownerInterface.table = NFS_AT(rdata_008AD488, 0x80);
    model.table = NFS_AT(rdata_008AD488);
    childInterface.table = NFS_AT(rdata_008AD230, 0x238);
}

void DrawVehicleResources::DeletePartValues() {
    auto* const firstHead = PartHead(*this);
    auto* node = firstHead->next;
    if (node == firstHead) return;
    do {
        DeleteOwned(node->part);
        // A part's destructor may update the links or replace the sentinel.
        node = node->next;
    } while (node != PartHead(*this));
}

void DrawVehicleResources::ReturnPartNodes(DrawVehicleRelease& release) {
    auto* head = PartHead(*this);
    auto* node = head->next;
    head->next = head;
    head = PartHead(*this);
    head->previous = head;
    auto* const emptyHead = PartHead(*this);
    const bool hasNodes = node != emptyHead;
    release.credit = 3;
    parts.size = 0;
    if (hasNodes) {
        do {
            auto* const next = Held(node->next);
            memory::FastMemFree(memory::kFastMem, node, sizeof(PartNode), nullptr);
            node = next;
        } while (node != PartHead(*this));
    }
    head = PartHead(*this);
    if (head) memory::FastMemFree(memory::kFastMem, head, sizeof(PartNode), nullptr);
    parts.head = nullptr;
}

void DrawVehicleResources::ShutdownVehicle(void* payload) {
    auto& release = *static_cast<DrawVehicleRelease*>(payload);
    auto* const owner = Held(release.owner);
    owner->InstallReleaseTables();
    void* const children = owner->childModels;
    release.credit = 4;
    DeleteOwned(children);
    owner->DeletePartValues();
    owner->ReturnPartNodes(release);

    owner->childInterface.table = NFS_AT(sharedUnitAndBaseInterface,
        __builtin_offsetof(::nfs::copy::SharedUnitAndBaseInterface, deleteCallback));
    void* const childRegistry = Held(owner->childInterface.registry);
    release.credit = 2;
    stl::SortedRemoveValue8(childRegistry, &owner->childInterface);
    release.credit = 1;
    owner->model.Destroy();
    owner->ownerInterface.table = NFS_AT(sharedUnitAndBaseInterface,
        __builtin_offsetof(::nfs::copy::SharedUnitAndBaseInterface, deleteCallback));
    void* const ownerRegistry = Held(owner->ownerInterface.registry);
    release.credit = 0;
    stl::SortedRemoveValue8(ownerRegistry, &owner->ownerInterface);
    release.credit = -1;
    owner->objectTable = NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorPrimaryTableOffset);
    owner->behaviorTable = NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorSecondaryTableOffset);
    reinterpret_cast<sim::SimObject*>(owner)->Destroy();
}

void DrawVehicleResources::ReleaseVehicleCredit(void* payload) {
    auto& release = *static_cast<DrawVehicleRelease*>(payload);
    auto* const owner = release.owner;
    const int credit = release.credit;
    release.credit = credit - 1;
    switch (credit) {
    case 4: stl::ElementFree_6b8db0(&owner->parts); break;
    case 3: sim::RegisteredInterface::ReleaseStorage(&owner->childInterface); break;
    case 2: IModel::ReleaseStorage(&owner->model); break;
    case 1: sim::RegisteredInterface::ReleaseStorage(&owner->ownerInterface); break;
    // The native unwind uses the base cleanup entry, not its normal destructor.
    case 0: ::nfs::attrib::Behavior::ReleaseBaseEntry(owner); break;
    }
}
void DrawVehicleResources::ReleaseVehicleRemaining(void* payload) {
    auto& release = *static_cast<DrawVehicleRelease*>(payload);
    if (release.credit >= 0)
        platform::RunWithRuntimeCleanup(ReleaseVehicleCredit, ReleaseVehicleRemaining, payload);
}
void NFS_THISCALL DrawVehicleResources::Destroy(void* storage) {
    DrawVehicleRelease release{static_cast<DrawVehicleResources*>(Held(storage))};
    platform::RunWithRuntimeCleanup(ShutdownVehicle, ReleaseVehicleRemaining, &release);
}

// Scalar pooled deletion keeps the by-value flags across destruction.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL DrawVehicleResources::Delete(void* storage, unsigned flags) {
    DrawVehicleResources::Destroy(storage);
    if ((flags & 1) != 0 && storage != nullptr)
        memory::FastMemFree(memory::kFastMem, storage, 0x84, nullptr);
    return storage;
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006b8de0, nfs::car::DrawVehicleResources::Destroy);
NFS_DIAGNOSTIC_CODE(0x006b8de0, nfs::car::DrawVehicleResources::Destroy);

NFS_BIND_CODE(0x006b9fe0, nfs::car::DrawVehicleResources::Delete);
NFS_DIAGNOSTIC_CODE(0x006b9fe0, nfs::car::DrawVehicleResources::Delete);
