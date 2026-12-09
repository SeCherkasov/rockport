#include "game/attrib/instances/attrib.h"
#include "core/hook.h"

namespace nfs::attrib {

unsigned NFS_THISCALL FindIndex(const IndexTable* table, unsigned key) {
    return table->FindIndex(key);
}

void* NFS_THISCALL DatabaseFindClass(void* database, unsigned class_key) {
    return Database::FindClass(static_cast<Database*>(database), class_key);
}

Collection* NFS_THISCALL ClassFindCollection(void* class_object, unsigned collection_key) {
    return Class::FindCollection(static_cast<Class*>(class_object), collection_key);
}

ClassFieldDesc* NFS_THISCALL ClassFindFieldAtOrAfter(const Class* object, unsigned key) {
    return object->FindFieldAtOrAfter(key);
}

int NFS_THISCALL ClassRemoveCollection(Class* object, const Collection* collection) {
    return object->RemoveCollection(collection) ? 1 : 0;
}
unsigned NFS_THISCALL ClassFieldCount(const Class* object) {
    return object->FieldCount();
}
unsigned NFS_THISCALL ClassFirstFieldKey(const Class* object) {
    return object->FirstFieldKey();
}

Collection* NFS_THISCALL ClassFindCollectionOrDefault(void* class_object,
                                                      unsigned collection_key) {
    return static_cast<Class*>(class_object)->FindCollectionOrDefault(collection_key);
}

Collection* FindCollection(unsigned class_key, unsigned collection_key) {
    return Database::FindCollection(class_key, collection_key);
}

Collection* FindCollectionOrDefault(unsigned class_key, unsigned collection_key) {
    return Database::FindCollectionOrDefault(class_key, collection_key);
}

unsigned TableNextKey(const IndexTable* table, unsigned index) {
    return table->NextKey(index);
}

unsigned NFS_THISCALL ClassFirstCollectionKey(void* class_object) {
    return static_cast<const Class*>(class_object)->FirstCollectionKey();
}

unsigned NFS_THISCALL ClassNextCollectionKey(void* class_object, unsigned key) {
    return static_cast<const Class*>(class_object)->NextCollectionKey(key);
}

unsigned NFS_THISCALL NextCollectionKey_456c70(void* self, unsigned key) {
    return static_cast<const Database*>(self)->NextClassKey(key);
}
}  // namespace nfs::attrib
namespace nfs::sweep25 {
template<unsigned Find>
void* NFS_THISCALL LookupNonZero(const ::nfs::attrib::IndexTable* table, unsigned key) {
    return ::nfs::attrib::IndexTable::Lookup(table, key);
}
}
NFS_BIND_CODE(0x00454cc0, nfs::attrib::FindIndex);
NFS_DIAGNOSTIC_CODE(0x00454cc0, nfs::attrib::FindIndex);
NFS_BIND_CODE(0x00454db0, nfs::attrib::FindIndex);
NFS_DIAGNOSTIC_CODE(0x00454db0, nfs::attrib::FindIndex);
NFS_BIND_CODE(0x00455fd0, nfs::attrib::FindCollection);
NFS_DIAGNOSTIC_CODE(0x00455fd0, nfs::attrib::FindCollection);
NFS_BIND_CODE(0x00455bc0, nfs::attrib::DatabaseFindClass);
NFS_DIAGNOSTIC_CODE(0x00455bc0, nfs::attrib::DatabaseFindClass);
NFS_BIND_CODE(0x00455960, nfs::attrib::ClassFindCollection);
NFS_DIAGNOSTIC_CODE(0x00455960, nfs::attrib::ClassFindCollection);
NFS_BIND_CODE(0x00457380, nfs::attrib::ClassFindFieldAtOrAfter);
NFS_DIAGNOSTIC_CODE(0x00457380, nfs::attrib::ClassFindFieldAtOrAfter);
NFS_BIND_CODE(0x004574a0, nfs::attrib::ClassRemoveCollection);
NFS_DIAGNOSTIC_CODE(0x004574a0, nfs::attrib::ClassRemoveCollection);
NFS_BIND_CODE(0x00451660, nfs::attrib::ClassFieldCount);
NFS_DIAGNOSTIC_CODE(0x00451660, nfs::attrib::ClassFieldCount);
NFS_BIND_CODE(0x00451670, nfs::attrib::ClassFirstFieldKey);
NFS_DIAGNOSTIC_CODE(0x00451670, nfs::attrib::ClassFirstFieldKey);
NFS_BIND_CODE(0x004559b0, nfs::attrib::ClassFindCollectionOrDefault);
NFS_DIAGNOSTIC_CODE(0x004559b0, nfs::attrib::ClassFindCollectionOrDefault);
NFS_BIND_CODE(0x00456050, nfs::attrib::FindCollectionOrDefault);
NFS_DIAGNOSTIC_CODE(0x00456050, nfs::attrib::FindCollectionOrDefault);
NFS_BIND_CODE(0x00456660, nfs::attrib::TableNextKey);
NFS_DIAGNOSTIC_CODE(0x00456660, nfs::attrib::TableNextKey);
NFS_BIND_CODE(0x004566b0, nfs::attrib::TableNextKey);
NFS_DIAGNOSTIC_CODE(0x004566b0, nfs::attrib::TableNextKey);
NFS_BIND_CODE(0x00456b00, nfs::attrib::ClassFirstCollectionKey);
NFS_DIAGNOSTIC_CODE(0x00456b00, nfs::attrib::ClassFirstCollectionKey);
NFS_BIND_CODE(0x00456b20, nfs::attrib::ClassNextCollectionKey);
NFS_DIAGNOSTIC_CODE(0x00456b20, nfs::attrib::ClassNextCollectionKey);
NFS_BIND_CODE(0x00456c70, nfs::attrib::NextCollectionKey_456c70);
NFS_DIAGNOSTIC_CODE(0x00456c70, nfs::attrib::NextCollectionKey_456c70);
NFS_BIND_CODE(0x00454d40, nfs::sweep25::LookupNonZero<0x00454cc0u>);
NFS_DIAGNOSTIC_CODE(0x00454d40, nfs::sweep25::LookupNonZero<0x00454cc0u>);
NFS_BIND_CODE(0x00454e30, nfs::sweep25::LookupNonZero<0x00454db0u>);
NFS_DIAGNOSTIC_CODE(0x00454e30, nfs::sweep25::LookupNonZero<0x00454db0u>);
