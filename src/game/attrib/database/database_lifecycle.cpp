#include "game/attrib/database/database.h"

#include "core/hash.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/attrib/instances/default_value.h"
#include "platform/runtime_cleanup.h"

namespace nfs::attrib {
namespace {

struct DatabaseLifetime {
    Database* object;
    const DatabaseHeader* header;
    int stage;
};

void RegisterType(Database* database, const ValueType* type) {
    MapInsertResult inserted{};
    MapInsert(&database->type_map, &inserted, type);
    ValueType* const descriptor = MapNodeValue(inserted.node);
    database->types.PushBack(&descriptor);
}

void ReleaseCurrentStage(void* payload) {
    auto& operation = *static_cast<DatabaseLifetime*>(payload);
    Database* const object = operation.object;
    switch (operation.stage + 1) {
    case 5: object->class_queue.Release(); break;
    case 4: object->queue.Release(); break;
    case 3: stl::Tidy<MapTraits>(&object->type_map); break;
    case 2: object->types.Release(); break;
    case 1: object->classes.ReleaseEntries(); break;
    case 0:
        object->vtable = reinterpret_cast<void*>(NFS_AT_INT(rdata_00893C2C, 0x10));
        break;
    }
}

void UnwindDatabase(void* payload) {
    auto& operation = *static_cast<DatabaseLifetime*>(payload);
    if (operation.stage < 0) {
        return;
    }
    // The constructor and destructor use the same six unwind actions.
    // Consume a stage before its callback so a nested failure continues lower.
    --operation.stage;
    platform::RunWithRuntimeCleanup(ReleaseCurrentStage, UnwindDatabase, payload);
}

void InitializeDatabase(void* payload) {
    auto& operation = *static_cast<DatabaseLifetime*>(payload);
    Database* const object = operation.object;
    const DatabaseHeader* const header = operation.header;
    object->self = object;
    object->vtable = DatabaseDispatchAddress();

    // 45ae40 arms the base before class-table allocation, then each member
    // only after the preceding member has completed construction.
    operation.stage = 0;
    object->classes.Initialize(header->class_buckets, kClassProbeLimit);
    operation.stage = 1;
    object->types.Buy(0);
    operation.stage = 2;
    MapConstruct(&object->type_map, nullptr, nullptr);
    operation.stage = 3;
    object->queue.Initialize();
    operation.stage = 4;
    object->class_queue.Initialize();
    operation.stage = 5;

    // This second reserve is part of the file loader's allocation order.
    object->classes.Reserve(header->class_buckets, kClassProbeLimit);
    object->type_count = header->type_count + 1;
    object->types.Reserve(object->type_count);
    DefaultValuePtr(header->max_value_size);

    ValueType fallback{0, kNoName, 0, 0, 0, nullptr};
    RegisterType(object, &fallback);
    const char* name = header->type_names;
    for (unsigned index = 0; index < header->type_count; ++index) {
        const unsigned slot = object->types.first != nullptr
            ? static_cast<unsigned>(object->types.last - object->types.first) : 0u;
        ValueType type;
        type.key = HashString(name);
        type.name = name;
        type.size = header->type_sizes[index];
        type.index = static_cast<unsigned short>(slot);
        type.unknown_0e = 0;
        type.handler = ValueType::HandlerFor(type.key);
        RegisterType(object, &type);
        while (*name != '\0') {
            ++name;
        }
        ++name;
    }
    operation.stage = -1;
}

void DestroyDatabase(void* payload) {
    auto& operation = *static_cast<DatabaseLifetime*>(payload);
    Database* const object = operation.object;
    object->vtable = DatabaseDispatchAddress();
    Map* const map = &object->type_map;
    MapNode* const root = map->head->parent;
    operation.stage = 5;
    stl::EraseSubtree<MapTraits>(map, root);
    map->head->parent = map->head;
    MapNode* const head = map->head;
    map->size = 0;
    head->left = head;
    map->head->right = map->head;
    object->types.Release();

    operation.stage = 4;
    object->class_queue.Release();
    operation.stage = 3;
    object->queue.Release();
    operation.stage = 2;
    stl::Tidy<MapTraits>(map);
    operation.stage = 1;
    object->types.Release();
    operation.stage = 0;
    object->classes.ReleaseEntries();
    object->vtable = reinterpret_cast<void*>(NFS_AT_INT(rdata_00893C2C, 0x10));
    operation.stage = -1;
}

}  // namespace

Database* Database::Initialize(const DatabaseHeader* header) {
    DatabaseLifetime operation{this, header, -1};
    platform::RunWithRuntimeCleanup(InitializeDatabase, UnwindDatabase, &operation);
    return this;
}

void Database::Destroy() {
    DatabaseLifetime operation{this, nullptr, -1};
    platform::RunWithRuntimeCleanup(DestroyDatabase, UnwindDatabase, &operation);
}

Database* Database::Delete(unsigned flags) {
    Destroy();
    if ((flags & 1u) != 0) {
        memory::AttributeAllocation::AdjustAccountedBytes(sizeof(Database), 0);
        if (this != nullptr) {
            memory::Free(this, sizeof(Database), nullptr);
        }
    }
    return this;
}

}  // namespace nfs::attrib
