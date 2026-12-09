#include "core/hook.h"
#include "core/original.h"
#include "game/dead/legacy/class_008a8a90.h"
#include "game/file/original_data/objects.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"

namespace nfs::dead {

__attribute__((naked, noipa))
Class_008A8A90* NFS_THISCALL DeleteFileObjectDispatch(Class_008A8A90*, unsigned) {
    NFS_DELETE_AFTER_BASE_DISPATCH(NFS_AT(rdata_008A8A80, 0x10), &memory::runtime::ReleaseUnspecified);
}

int NFS_THISCALL CallFileObjectHook(Class_008A8A90* self, unsigned value) {
    Class_008A8A90::Hook* const hook = self->hook;
    return hook != nullptr ? hook(self, value) : 0;
}

}  // namespace nfs::dead

NFS_BIND_CODE(0x006519c0, nfs::dead::CallFileObjectHook);
NFS_DIAGNOSTIC_CODE(0x006519c0, nfs::dead::CallFileObjectHook);
NFS_BIND_CODE(0x0065c000, nfs::dead::DeleteFileObjectDispatch);
NFS_DIAGNOSTIC_CODE(0x0065c000, nfs::dead::DeleteFileObjectDispatch);
