#include "core/field.h"
#include "game/attrib/original_data/owned_record_names.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL UnloadVault_5ee0f0(void* self);
}  // namespace nfs::attrib
namespace nfs::race {
void* NFS_THISCALL FindByName_5e3e60(void* self, const char* name);
}  // namespace nfs::race



// UnloadVault, zGameplay.obj.

namespace nfs::race {
namespace {// 0x005E3E60, FindByName: thiscall, one stack word, `ret 0x4`.
using FindByName5eece0Fn = void* NFS_THISCALL(void* self, const char* name);
// 0x005EE0F0, UnloadVault: thiscall, bare `ret`.
using Unload5eece0Fn = void NFS_THISCALL(void* self);

}  // namespace

// 0x005EECE0, 17 bytes. Unloads (0x005EE0F0, a tail jump) the vault this
// GManager finds (0x005E3E60) under the name at 0x008A3A7C. Thiscall, bare
// `ret`.
void NFS_THISCALL UnloadVault_5eece0(void* self) {
    void* const vault = ::nfs::Named<FindByName5eece0Fn>(&::nfs::race::FindByName_5e3e60)(
        self, reinterpret_cast<const char*>(NFS_AT(gameplayCoreVaultName)));
    ::nfs::Named<Unload5eece0Fn>(&::nfs::attrib::UnloadVault_5ee0f0)(vault);
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005eece0, nfs::race::UnloadVault_5eece0);
NFS_DIAGNOSTIC_CODE(0x005eece0, nfs::race::UnloadVault_5eece0);
