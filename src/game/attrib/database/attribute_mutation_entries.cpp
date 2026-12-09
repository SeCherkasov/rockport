#include "game/attrib/instances/attrib.h"

#include "core/hook.h"

namespace nfs::attrib {

unsigned NFS_THISCALL EntryTableRepair(EntryTable* table, unsigned home,
                                       unsigned hole) {
    return table->Repair(home, hole);
}

void* NFS_THISCALL EntryTake(EntryTable* table, Entry* entry, unsigned base,
                             bool repair) {
    return table->Take(entry, base, repair);
}

bool NFS_THISCALL RemoveAttribute(Collection* collection, unsigned key) {
    if (key == 0) {
        return false;
    }
    return collection->RemoveAttribute(key);
}

bool NFS_THISCALL CursorResizeArray(EntryCursor* cursor, unsigned count) {
    return cursor->ResizeArray(count);
}

void NFS_STDCALL CopyAllAttributes(Collection* destination, CollectionHandle* handle,
                                    Collection* source, bool walkParents) {
    Collection::CopyAllAttributes(destination, handle, source, walkParents);
}

// 458e70 returns only AL. No full-EAX residue is promised by this bool front.
bool NFS_THISCALL CopyAttributeValue(Collection* destination, unsigned key,
                                     Collection* source) {
    return Collection::CopyAttributeValue(destination, key, source);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00453be0, nfs::attrib::EntryTableRepair);
NFS_DIAGNOSTIC_CODE(0x00453be0, nfs::attrib::EntryTableRepair);
NFS_BIND_CODE(0x004557d0, nfs::attrib::EntryTake);
NFS_DIAGNOSTIC_CODE(0x004557d0, nfs::attrib::EntryTake);
NFS_BIND_CODE(0x00459410, nfs::attrib::RemoveAttribute);
NFS_DIAGNOSTIC_CODE(0x00459410, nfs::attrib::RemoveAttribute);
NFS_BIND_CODE(0x00459090, nfs::attrib::CursorResizeArray);
NFS_DIAGNOSTIC_CODE(0x00459090, nfs::attrib::CursorResizeArray);
NFS_BIND_CODE(0x00459700, nfs::attrib::CopyAllAttributes);
NFS_DIAGNOSTIC_CODE(0x00459700, nfs::attrib::CopyAllAttributes);
NFS_BIND_CODE(0x00458e70, nfs::attrib::CopyAttributeValue);
NFS_DIAGNOSTIC_CODE(0x00458e70, nfs::attrib::CopyAttributeValue);
