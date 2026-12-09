#include "game/containers/packed_group_relocation.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::message {
}  // namespace nfs::message



// LoadGroup, zMain.obj.

namespace nfs::init {
// 0x006274D0, 32 bytes. Resolves `data` into a group (0x005D3C50, cdecl,
// three words: data, 1, 0) and fixes it up (0x005D7AD0, cdecl, group, 0).
// Cdecl, `ret`; answers the group.
using Fix6274d0Fn = unsigned (void* group, unsigned zero);

void* LoadGroup_6274d0(void* data) {
    void* const group = ::nfs::containers::PackedGroupRelocation::Resolve(data, 1u, 0u);
    ::nfs::CodeAt<Fix6274d0Fn>(0x005d7ad0u)(group, 0u);
    return group;
}

}  // namespace nfs::init

NFS_BIND_CODE(0x006274d0, nfs::init::LoadGroup_6274d0);
NFS_DIAGNOSTIC_CODE(0x006274d0, nfs::init::LoadGroup_6274d0);
