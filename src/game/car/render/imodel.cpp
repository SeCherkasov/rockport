#include "game/car/physics/vehicle_registries.h"
#include "game/sim/interface_list_storage.h"
#include "game/car/render/imodel.h"
#include "game/memory/scalar_deleting_storage.h"

#include "core/hook.h"
#include "game/array/erase.h"
#include "game/containers/pair_array.h"
#include "game/containers/policy_array.h"
#include "game/sim/interface_registry.h"
#include "game/sim/registered_interface.h"
#include "platform/runtime_cleanup.h"
#include "game/array/original_data/objects.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::array {
struct Reserve_6745f0;
template <class Policy> void NFS_THISCALL Reserve(Array*, unsigned);
}
namespace nfs::stl {
struct Pair;
struct PairVector;
void* FindPairByKey_5d51f0(const void*, const void*, unsigned);
Pair* NFS_THISCALL EraseRange(PairVector*, Pair*, Pair*);
}

namespace nfs::car {
namespace {
struct __attribute__((may_alias)) ModelIndexEntry {
    unsigned volatile id;
    IModel* volatile model;
};
// Both global arrays use the accepted policy-array header. Volatile fields
// retain the native reloads when a record aliases its own array header.
template <class Entry> struct __attribute__((may_alias)) ModelArray {
    void** volatile table;
    Entry* volatile entries;
    unsigned volatile capacity;
    unsigned volatile count;
};
using ModelIndex = ModelArray<ModelIndexEntry>;
using ModelList = ModelArray<unsigned>;
struct __attribute__((may_alias)) ModelCallbacks {
    void* unknown;
    using Update = void NFS_THISCALL(IModel*, unsigned);
    Update* onStep;
};
static_assert(sizeof(ModelIndexEntry) == 8);
static_assert(sizeof(ModelIndex) == 16);
static_assert(sizeof(ModelList) == 16);
ModelIndex& Index() { return *reinterpret_cast<ModelIndex*>(NFS_AT(carModelIdRegistry)); }
ModelList& Models() { return *reinterpret_cast<ModelList*>(NFS_AT(worldModelRegistry)); }
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
template <class T> T* Offset(T* pointer, unsigned bytes) {
    return reinterpret_cast<T*>(Address(pointer) + bytes);
}
}  // namespace

void IModel::UpdateAllEncoded(unsigned stepBits) {
    auto& list = Models();
    unsigned* cursor = list.entries;
    unsigned end = Address(cursor) + (list.count << 2);
    while (Address(cursor) != end) {
        auto* const model = reinterpret_cast<IModel*>(
            *static_cast<volatile unsigned*>(cursor));
        const auto* const callbacks =
            reinterpret_cast<const ModelCallbacks*>(model->table);
        callbacks->onStep(model, stepBits);

        // Native 6f0f48 reloads the end after each callback. The current
        // cursor stays in the original storage even if the list changes.
        unsigned* const entries = list.entries;
        const unsigned count = list.count;
        cursor = Offset(cursor, 4u);
        end = Address(entries) + (count << 2);
    }
}

IModel::Visitor* IModel::VisitSnapshot(Visitor* visitor) {
    return VisitSnapshotArgument(visitor);
}

IModel::Visitor* IModel::VisitSnapshotArgument(Visitor* const& visitor) {
    auto& list = Models();
    const unsigned count = list.count;
    unsigned* cursor = list.entries;
    const unsigned end = Address(cursor) + (count << 2);
    Visitor* const action = static_cast<Visitor* const volatile&>(visitor);
    while (Address(cursor) != end) {
        const unsigned model = *static_cast<volatile unsigned*>(cursor);
        action(reinterpret_cast<IModel*>(model));
        cursor = Offset(cursor, 4u);
    }
    return action;
}

void IModel::RegisterIdentity() {
    auto& counter = *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_0092C684));
    const unsigned id = counter + 1u;
    counter = id;
    modelId = id;
    auto& index = Index();
    unsigned count = index.count;
    if (count >= index.capacity) {
        auto* const array = reinterpret_cast<array::pairs::PairVec*>(&index);
        auto* const table = index.table;
        const unsigned wanted =
            reinterpret_cast<array::pairs::PairVec::GrowToFn*>(table[3])(array, count + 1u);
        array->Reserve(wanted);
        count = index.count;
    }
    ModelIndexEntry* const entry = Offset(index.entries, count << 3);
    if (entry != nullptr) {
        entry->id = id;
        entry->model = this;
        index.count = index.count + 1u;
    } else {
        index.count = count + 1u;
    }
}
void IModel::RemoveIdentity() {
    const unsigned id = modelId;
    auto& index = Index();
    const unsigned count = index.count;
    ModelIndexEntry* const first = index.entries;
    void* const found = stl::FindPairByKey_5d51f0(first, Offset(first, count << 3), id);
    stl::EraseRange(reinterpret_cast<stl::PairVector*>(&index),
                   static_cast<stl::Pair*>(found),
                   reinterpret_cast<stl::Pair*>(Address(found) + 8u));
}
void IModel::RegisterModel() {
    const unsigned anchor = Address(this) + 0xcu;
    const unsigned model = anchor != 0u ? anchor - 0xcu : 0u;
    auto& list = Models();
    unsigned count = list.count;
    if (count >= list.capacity) {
        auto* const array = reinterpret_cast<array::Array*>(&list);
        auto* const table = list.table;
        const unsigned wanted =
            reinterpret_cast<array::Array::GrowToFn*>(table[3])(array, count + 1u);
        array::Reserve<array::Reserve_6745f0>(array, wanted);
        count = list.count;
    }
    auto* const entry = Offset(list.entries, count << 2);
    if (entry != nullptr) {
        *static_cast<volatile unsigned*>(entry) = model;
        list.count = list.count + 1u;
    } else {
        list.count = count + 1u;
    }
}
void IModel::RemoveModel() {
    const unsigned anchor = Address(this) + 0xcu;
    const unsigned model = anchor != 0u ? anchor - 0xcu : 0u;
    auto& list = Models();
    unsigned* first = list.entries;
    unsigned* const last = Offset(first, list.count << 2);
    unsigned* hole = first;
    while (hole != last && *static_cast<volatile unsigned*>(hole) != model)
        hole = Offset(hole, 4u);
    if (hole != last) {
        for (unsigned* input = Offset(hole, 4u); input != last; input = Offset(input, 4u)) {
            const unsigned value = *static_cast<volatile unsigned*>(input);
            if (value != model) {
                *static_cast<volatile unsigned*>(hole) = value;
                first = list.entries;
                hole = Offset(hole, 4u);
            }
        }
    }
    unsigned* const end = Offset(first, list.count << 2);
    if (hole != end) array::EraseRange(&list, hole, end);
}

struct IModel::Lifetime {
    IModel* model;
    sim::InterfaceRegistry* registry;
    volatile int stage = -1;
    void* result = nullptr;
};
void IModel::ReleaseCredit(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    const int stage = lifetime.stage;
    lifetime.stage = stage - 1;
    if (stage == 1) lifetime.model->RemoveIdentity();
    else if (stage == 0)
        reinterpret_cast<sim::RegisteredInterface*>(lifetime.model)->Release();
}
void IModel::ReleaseRemaining(void* payload) {
    if (static_cast<Lifetime*>(payload)->stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
}
void IModel::ConstructStorage(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    auto* const model = lifetime.model;
    auto* const registry = lifetime.registry;
    model->table = NFS_AT(sharedUnitAndBaseInterface, 4u);
    model->registry = registry;
    registry->Insert(CodeAddress(0x0068b7e0u), model);
    lifetime.stage = 0;
    model->RegisterIdentity();
    lifetime.stage = 1;
    model->RegisterModel();
    model->table = NFS_AT(rdata_008AC2C0);
    lifetime.stage = -1;
}
IModel* IModel::Initialize(void* storage, sim::InterfaceRegistry* registry) {
    Lifetime lifetime{static_cast<IModel*>(storage), registry};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseRemaining, &lifetime);
    return lifetime.model;
}
void IModel::DestroyStorage(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    auto* const model = lifetime.model;
    model->table = NFS_AT(rdata_008AC2C0);
    lifetime.stage = 0;
    model->RemoveModel();
    model->RemoveIdentity();
    sim::InterfaceRegistry* const registry = model->registry;
    lifetime.stage = -1;
    model->table = NFS_AT(sharedUnitAndBaseInterface, 4u);
    lifetime.result = registry->Remove(model);
}
void* IModel::DestroyResult() {
    Lifetime lifetime{this, nullptr};
    platform::RunWithRuntimeCleanup(DestroyStorage, ReleaseRemaining, &lifetime);
    return lifetime.result;
}
void IModel::Destroy() { (void)DestroyResult(); }
void NFS_THISCALL IModel::ReleaseStorage(void* storage) {
    static_cast<IModel*>(storage)->Destroy();
}

struct IModelEntries {
    static void* Destroy(void* model) { return static_cast<IModel*>(model)->DestroyResult(); }
    static IModel::Visitor* Visit(IModel::Visitor* const& visitor) {
        return IModel::VisitSnapshotArgument(visitor);
    }
};
__attribute__((naked)) IModel::Visitor* VisitModels(IModel::Visitor*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&IModelEntries::Visit));
}
void* NFS_THISCALL Construct_6b5900(void* storage, void* registry) {
    return IModel::Initialize(storage, static_cast<sim::InterfaceRegistry*>(registry));
}
__attribute__((naked)) void NFS_THISCALL Destroy_6b5870(void*) {
    asm volatile("push %%ecx\n\tcall %P0\n\tlea 4(%%esp),%%esp\n\tret"
                 :: "i"(&IModelEntries::Destroy));
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006b5900, nfs::car::Construct_6b5900);
NFS_DIAGNOSTIC_CODE(0x006b5900, nfs::car::Construct_6b5900);
NFS_BIND_CODE(0x006b5870, nfs::car::Destroy_6b5870);
NFS_DIAGNOSTIC_CODE(0x006b5870, nfs::car::Destroy_6b5870);
NFS_BIND_CODE(0x0074cda0, nfs::car::VisitModels);
NFS_DIAGNOSTIC_CODE(0x0074cda0, nfs::car::VisitModels);

NFS_BIND_CODE(0x006b5970,
    nfs::memory::DeleteOwnedStorage<0x006b5970, &nfs::car::IModel::ReleaseStorage>);
NFS_DIAGNOSTIC_CODE(0x006b5970,
    nfs::memory::DeleteOwnedStorage<0x006b5970, &nfs::car::IModel::ReleaseStorage>);
