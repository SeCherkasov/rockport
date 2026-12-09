#include "game/containers/partition_sort.h"
#include "game/attrib/types/type_registry.h"

#include <new>

#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"


namespace nfs::attrib {
namespace {

TypeRegistry** const kRegistry =
    reinterpret_cast<TypeRegistry**>(NFS_AT_INT(data_0090DCCC));
void** const kDatabaseHandler = reinterpret_cast<void**>(NFS_AT_INT(data_0090DCC0));
void** const kClassHandler = reinterpret_cast<void**>(NFS_AT_INT(data_0090DCC4));
void** const kCollectionHandler = reinterpret_cast<void**>(NFS_AT_INT(data_0090DCC8));
const unsigned* const kDatabaseTypeKey =
    reinterpret_cast<const unsigned*>(NFS_AT_INT(data_0090DCE0));
const unsigned* const kClassTypeKey =
    reinterpret_cast<const unsigned*>(NFS_AT_INT(data_0090DCE4));
const unsigned* const kCollectionTypeKey =
    reinterpret_cast<const unsigned*>(NFS_AT_INT(data_0090DCE8));

constexpr auto kDatabaseVtable = NFS_DATA_LOCATION(rdata_00893C2C, 0x14);
constexpr auto kClassVtable = NFS_DATA_LOCATION(rdata_00893C2C, 0x24);
constexpr auto kCollectionVtable = NFS_DATA_LOCATION(rdata_00893C2C, 0x34);

struct RegistryConstruction {
    void* allocation;
    bool armed;
};

void InitializeRegistry(void* payload) {
    auto& operation = *static_cast<RegistryConstruction*>(payload);
    TypeRegistry* registry = nullptr;
    if (operation.allocation != nullptr) {
        registry = ::new (operation.allocation) TypeRegistry;
        registry = registry->Initialize(3);
    }
    // 459b4e publishes while state 0 is still armed; 459b5d disarms it.
    *kRegistry = registry;
    operation.armed = false;
}

void ReleaseFailedRegistry(void* payload) {
    auto& operation = *static_cast<RegistryConstruction*>(payload);
    if (!operation.armed) {
        return;
    }
    operation.armed = false;
    // Funclet 869e10 frees the captured raw header, not its item buffer.
    memory::FreeAccounted(operation.allocation, sizeof(TypeRegistry), nullptr);
}

void* CreateHandler(unsigned vtable) {
    memory::AttributeAllocation::AdjustAccountedBytes(4, 1);
    void* const handler = memory::Alloc(4, nullptr);
    if (handler != nullptr) {
        ::new (handler) unsigned(vtable);
    }
    return handler;
}

}  // namespace

TypeRegistry* TypeRegistry::Initialize(unsigned requestedCapacity) {
    capacity = requestedCapacity;
    const unsigned bytes = requestedCapacity * sizeof(TypeEntry);
    memory::AttributeAllocation::AdjustAccountedBytes(bytes, 1);
    items = nullptr;
    count = 0;
    if (bytes != 0) {
        items = static_cast<TypeEntry*>(memory::Alloc(bytes, nullptr));
    }
    return this;
}

void TypeRegistry::ReleaseStorage() {
    const unsigned bytes = capacity * sizeof(TypeEntry);
    TypeEntry* const allocation = items;
    memory::AttributeAllocation::AdjustAccountedBytes(bytes, 0);
    if (allocation != nullptr && bytes != 0) {
        memory::Free(allocation, bytes, nullptr);
    }
}

TypeRegistry* TypeRegistry::Delete(TypeRegistry* registry, unsigned flags) {
    registry->ReleaseStorage();
    if ((flags & 1u) != 0) {
        memory::AttributeAllocation::AdjustAccountedBytes(sizeof(TypeRegistry), 0);
        memory::Free(registry, sizeof(TypeRegistry), nullptr);
    }
    return registry;
}

TypeRegistry* TypeRegistry::Acquire() {
    if (*kRegistry != nullptr) {
        return *kRegistry;
    }

    memory::AttributeAllocation::AdjustAccountedBytes(sizeof(TypeRegistry), 1);
    void* const allocation = memory::Alloc(sizeof(TypeRegistry), nullptr);
    RegistryConstruction operation{allocation, true};
    platform::RunWithRuntimeCleanup(
        InitializeRegistry, ReleaseFailedRegistry, &operation);

    *kDatabaseHandler = CreateHandler(NFS_LOCATION_ADDRESS(kDatabaseVtable));
    *kClassHandler = CreateHandler(NFS_LOCATION_ADDRESS(kClassVtable));
    void* const collectionHandler = CreateHandler(NFS_LOCATION_ADDRESS(kCollectionVtable));

    // Allocation callbacks may replace the singleton or earlier handlers.
    TypeRegistry* const registry = *kRegistry;
    TypeEntry* slot = &registry->items[registry->count];
    ++registry->count;
    slot->key = *kDatabaseTypeKey;
    slot->handler = *kDatabaseHandler;

    slot = &registry->items[registry->count];
    ++registry->count;
    slot->key = *kClassTypeKey;
    slot->handler = *kClassHandler;

    slot = &registry->items[registry->count];
    ++registry->count;
    const unsigned collectionKey = *kCollectionTypeKey;
    // 459c5b/5e stores this pair in the opposite order to the first two.
    slot->handler = collectionHandler;
    slot->key = collectionKey;

    TypeEntry* const first = registry->items;
    const unsigned count = registry->count;
    *kCollectionHandler = collectionHandler;
    const unsigned firstAddress = reinterpret_cast<unsigned>(first);
    const unsigned lastAddress = firstAddress + count * sizeof(TypeEntry);
    const int ideal = static_cast<int>(lastAddress - firstAddress) >> 3;
    nfs::containers::PartitionSort::SortTypeHandlers(reinterpret_cast<unsigned char*>(first),
                     reinterpret_cast<unsigned char*>(lastAddress), ideal);
    return registry;
}

void TypeRegistry::Shutdown() {
    TypeRegistry* const registry = *kRegistry;
    if (registry == nullptr) {
        return;
    }
    Delete(registry, 1);
    *kRegistry = nullptr;

    void** const handlers[] = {kDatabaseHandler, kClassHandler, kCollectionHandler};
    for (void** const handler : handlers) {
        memory::AttributeAllocation::AdjustAccountedBytes(4, 0);
        void* const allocation = *handler;
        if (allocation != nullptr) {
            memory::Free(allocation, 4, nullptr);
        }
    }
}

}  // namespace nfs::attrib
