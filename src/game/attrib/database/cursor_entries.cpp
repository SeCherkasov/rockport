#include "game/attrib/instances/attrib.h"
#include "core/hook.h"

namespace nfs::attrib {
Collection* NFS_THISCALL CursorGetOwner(const EntryCursor* cursor) {
    return cursor->owner;
}
EntryCursor* NFS_THISCALL CursorInit(EntryCursor* cursor, CollectionHandle* handle,
                                    Collection* owner, Entry* entry) {
    return cursor->Initialize(handle, owner, entry);
}
EntryCursor* NFS_THISCALL CursorInitEmpty(EntryCursor* cursor) {
    return cursor->InitializeEmpty();
}
EntryCursor* NFS_THISCALL CursorCopy(EntryCursor* cursor, const EntryCursor* other) {
    return cursor->CopyFrom(other);
}
EntryCursor* NFS_THISCALL CursorAssign(EntryCursor* cursor, const EntryCursor* other) {
    return cursor->AssignFrom(other);
}
void NFS_THISCALL CursorRelease(EntryCursor* cursor) { cursor->Release(); }
void* NFS_THISCALL CursorGetValuePtr(EntryCursor* cursor, int index) {
    return cursor->ValuePointer(index);
}
unsigned NFS_THISCALL CursorGetCount(EntryCursor* cursor) { return cursor->Count(); }
bool NFS_THISCALL CursorHasEntry(const EntryCursor* cursor) { return cursor->HasEntry(); }
unsigned NFS_THISCALL CursorGetTypeKey(const EntryCursor* cursor) { return cursor->TypeKey(); }
EntryCursor* NFS_THISCALL CollectionFindCursor(Collection* collection,
        EntryCursor* result, CollectionHandle* handle, unsigned key) {
    return Collection::FindCursor(collection, result, handle, key);
}
EntryCursor* NFS_THISCALL HandleFindCursor(CollectionHandle* handle,
        EntryCursor* result, unsigned key) { return handle->FindCursor(result, key); }
bool NFS_THISCALL HandleTryFindCursor(CollectionHandle* handle, unsigned key,
        EntryCursor* result) { return handle->TryFindCursor(key, result); }
}  // namespace nfs::attrib

NFS_BIND_CODE(0x004540e0, nfs::attrib::CollectionFindCursor);
NFS_BIND_CODE(0x00452d30, nfs::attrib::CursorGetOwner);
NFS_DIAGNOSTIC_CODE(0x00452d30, nfs::attrib::CursorGetOwner);
NFS_DIAGNOSTIC_CODE(0x004540e0, nfs::attrib::CollectionFindCursor);
NFS_BIND_CODE(0x004546c0, nfs::attrib::HandleFindCursor);
NFS_DIAGNOSTIC_CODE(0x004546c0, nfs::attrib::HandleFindCursor);
NFS_BIND_CODE(0x00454760, nfs::attrib::HandleTryFindCursor);
NFS_DIAGNOSTIC_CODE(0x00454760, nfs::attrib::HandleTryFindCursor);
NFS_BIND_CODE(0x00452b40, nfs::attrib::CursorCopy);
NFS_DIAGNOSTIC_CODE(0x00452b40, nfs::attrib::CursorCopy);
NFS_BIND_CODE(0x00454a30, nfs::attrib::CursorCopy);
NFS_DIAGNOSTIC_CODE(0x00454a30, nfs::attrib::CursorCopy);
NFS_BIND_CODE(0x00452b70, nfs::attrib::CursorInit);
NFS_DIAGNOSTIC_CODE(0x00452b70, nfs::attrib::CursorInit);
NFS_BIND_CODE(0x00452b30, nfs::attrib::CursorInitEmpty);
NFS_DIAGNOSTIC_CODE(0x00452b30, nfs::attrib::CursorInitEmpty);
NFS_BIND_CODE(0x00452bd0, nfs::attrib::CursorRelease);
NFS_DIAGNOSTIC_CODE(0x00452bd0, nfs::attrib::CursorRelease);
NFS_BIND_CODE(0x00454a60, nfs::attrib::CursorRelease);
NFS_DIAGNOSTIC_CODE(0x00454a60, nfs::attrib::CursorRelease);
NFS_BIND_CODE(0x00452c50, nfs::attrib::CursorHasEntry);
NFS_DIAGNOSTIC_CODE(0x00452c50, nfs::attrib::CursorHasEntry);
NFS_BIND_CODE(0x00458660, nfs::attrib::CursorGetTypeKey);
NFS_DIAGNOSTIC_CODE(0x00458660, nfs::attrib::CursorGetTypeKey);
NFS_BIND_CODE(0x00452be0, nfs::attrib::CursorAssign);
NFS_DIAGNOSTIC_CODE(0x00452be0, nfs::attrib::CursorAssign);
NFS_BIND_CODE(0x00452d40, nfs::attrib::CursorGetCount);
NFS_DIAGNOSTIC_CODE(0x00452d40, nfs::attrib::CursorGetCount);
NFS_BIND_CODE(0x00454c30, nfs::attrib::CursorGetValuePtr);
NFS_DIAGNOSTIC_CODE(0x00454c30, nfs::attrib::CursorGetValuePtr);

// Exact native thiscall-zero relay aliases of this existing owner entry.
NFS_BIND_CODE(0x005d94f0, nfs::attrib::CursorRelease);
NFS_DIAGNOSTIC_CODE(0x005d94f0, nfs::attrib::CursorRelease);
NFS_BIND_CODE(0x0068a250, nfs::attrib::CursorRelease);
NFS_DIAGNOSTIC_CODE(0x0068a250, nfs::attrib::CursorRelease);
NFS_BIND_CODE(0x00762440, nfs::attrib::CursorRelease);
NFS_DIAGNOSTIC_CODE(0x00762440, nfs::attrib::CursorRelease);
