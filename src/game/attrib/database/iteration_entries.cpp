#include "game/attrib/instances/attrib.h"
#include "core/hook.h"

namespace nfs::attrib {

unsigned CollectionTableNextKey(const Collection* table, unsigned index) {
    return reinterpret_cast<const EntryTable*>(table)->NextKey(index);
}
unsigned NFS_THISCALL CollectionNextKey(const Collection* collection,
                                        unsigned key, bool* phase) {
    return collection->NextKey(key, phase);
}
CollectionIter* NFS_THISCALL IterInit(CollectionIter* iterator,
                                      Collection* collection) {
    return iterator->Initialize(collection);
}
bool NFS_THISCALL IterNext(CollectionIter* iterator) {
    unsigned reply = iterator->Advance();
    // The external entry historically returns a full zero or one in EAX.
    asm volatile("" : "+a"(reply));
    return reply;
}
CollectionIter* NFS_THISCALL HandleIter(CollectionHandle* handle,
                                        CollectionIter* result) {
    return handle->Begin(result);
}

unsigned NFS_THISCALL FirstKey_454280(void* source, bool* phase) {
    CollectionIter cursor;
    cursor.Initialize(static_cast<Collection*>(source));
    *phase = cursor.phase;
    return cursor.key;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x004532c0, nfs::attrib::CollectionTableNextKey);
NFS_DIAGNOSTIC_CODE(0x004532c0, nfs::attrib::CollectionTableNextKey);
NFS_BIND_CODE(0x004542c0, nfs::attrib::CollectionNextKey);
NFS_DIAGNOSTIC_CODE(0x004542c0, nfs::attrib::CollectionNextKey);
NFS_BIND_CODE(0x00454360, nfs::attrib::IterInit);
NFS_DIAGNOSTIC_CODE(0x00454360, nfs::attrib::IterInit);
NFS_BIND_CODE(0x004543c0, nfs::attrib::IterNext);
NFS_DIAGNOSTIC_CODE(0x004543c0, nfs::attrib::IterNext);
NFS_BIND_CODE(0x004547f0, nfs::attrib::HandleIter);
NFS_DIAGNOSTIC_CODE(0x004547f0, nfs::attrib::HandleIter);

NFS_BIND_CODE(0x00454280, nfs::attrib::FirstKey_454280);
NFS_DIAGNOSTIC_CODE(0x00454280, nfs::attrib::FirstKey_454280);
