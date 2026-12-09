#include "game/attrib/database/current_database.h"
#include "game/attrib/images/export_loader.h"

#include "game/attrib/collections/collection.h"
#include "game/attrib/database/attribute_class.h"
#include "game/attrib/images/chunk_image.h"
#include "game/attrib/instances/attribute_records.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::attrib {
namespace {

struct ExportConstruction {
    ChunkImage* image;
    const unsigned* key;
    const char* name;
    const void* data;
    void* allocation;
    unsigned bytes;
    bool armed;
};

void* AllocateExport(unsigned bytes) {
    memory::AttributeAllocation::AdjustAccountedBytes(bytes, 1);
    return bytes != 0 ? memory::Alloc(bytes, nullptr) : nullptr;
}

void ReleaseFailedExport(void* payload) {
    auto& operation = *static_cast<ExportConstruction*>(payload);
    if (!operation.armed) {
        return;
    }
    operation.armed = false;
    memory::AttributeAllocation::AdjustAccountedBytes(operation.bytes, 0);
    if (operation.allocation != nullptr && operation.bytes != 0) {
        memory::Free(operation.allocation, operation.bytes, nullptr);
    }
}

void ConstructDatabaseExport(void* payload) {
    auto& operation = *static_cast<ExportConstruction*>(payload);
    auto* object = static_cast<Database*>(operation.allocation);
    if (object != nullptr) {
        object = object->Initialize(static_cast<const DatabaseHeader*>(operation.data));
    }
    ::nfs::attrib::CurrentDatabase() = object;
    ++operation.image->ref_count;
    operation.image->SetExport(operation.key, ::nfs::attrib::CurrentDatabase(), 0);
    operation.armed = false;
}

void ConstructClassExport(void* payload) {
    auto& operation = *static_cast<ExportConstruction*>(payload);
    auto* object = static_cast<Class*>(operation.allocation);
    if (object != nullptr) {
        object = object->Initialize(static_cast<const ClassHeader*>(operation.data),
                                    reinterpret_cast<unsigned*>(operation.image));
    }
    operation.image->SetExport(operation.key, object, 0);
    operation.armed = false;
}

void ConstructCollectionExport(void* payload) {
    auto& operation = *static_cast<ExportConstruction*>(payload);
    auto* object = static_cast<Collection*>(operation.allocation);
    if (object != nullptr) {
        object = object->InitializeFromData(
            static_cast<const CollectionHeader*>(operation.data),
            reinterpret_cast<unsigned*>(operation.image));
    }
    if (operation.name != nullptr) {
        object->unknown_28 = reinterpret_cast<unsigned>(operation.name);
    }
    operation.image->SetExport(operation.key, object, 0);
    operation.armed = false;
}

}  // namespace

void AttributeExportLoader::LoadDatabase(ChunkImage* image, const unsigned* key,
                                        const void* data) {
    ExportConstruction operation{image, key, nullptr, data,
        AllocateExport(sizeof(Database)), sizeof(Database), true};
    // 45ad50/45c170/4584f0 keep new-expression cleanup armed through SetExport,
    // not only through construction. It frees the captured block, not members.
    platform::RunWithRuntimeCleanup(ConstructDatabaseExport, ReleaseFailedExport,
                                    &operation);
}

void AttributeExportLoader::LoadClass(ChunkImage* image, const unsigned* key,
                                     const void* data) {
    const auto* const header = static_cast<const ClassHeader*>(data);
    IndexTable* const classes = database::ClassTable();
    const unsigned classKey = header->key;
    if (IndexTable::Lookup(classes, classKey) != nullptr) {
        return;
    }
    ExportConstruction operation{image, key, nullptr, data,
        AllocateExport(sizeof(Class)), sizeof(Class), true};
    platform::RunWithRuntimeCleanup(ConstructClassExport, ReleaseFailedExport,
                                    &operation);
}

void AttributeExportLoader::LoadCollection(ChunkImage* image, const unsigned* key,
                                          const char* name, const void* data) {
    const auto* const header = static_cast<const CollectionHeader*>(data);
    IndexTable* const classes = database::ClassTable();
    const unsigned classKey = header->class_key;
    auto* const owner = static_cast<Class*>(
        IndexTable::Lookup(classes, classKey));
    if (owner == nullptr) {
        return;
    }
    IndexTable* const collections = &owner->self->collections;
    const unsigned collectionKey = header->name_key;
    if (IndexTable::Lookup(collections, collectionKey) != nullptr) {
        return;
    }
    ExportConstruction operation{image, key, name, data,
        AllocateExport(sizeof(Collection)), sizeof(Collection), true};
    platform::RunWithRuntimeCleanup(ConstructCollectionExport, ReleaseFailedExport,
                                    &operation);
}

}  // namespace nfs::attrib
