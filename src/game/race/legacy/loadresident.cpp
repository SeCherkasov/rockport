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
unsigned NFS_THISCALL GVault_LoadResident(void* self, unsigned base);
}  // namespace nfs::attrib
namespace nfs::race {
void* NFS_THISCALL FindByName_5e3e60(void* self, const char* name);
}  // namespace nfs::race



// LoadResident, zGameplay.obj.

namespace nfs::race {
namespace {// 0x005E3E60, FindByName: thiscall, one stack word, `ret 0x4`.
using FindByName5eece0Fn = void* NFS_THISCALL(void* self, const char* name);
// 0x005F65F0, GVault::LoadResident: thiscall, one stack word, `ret 0x4`.
using Load5f7370Fn = unsigned NFS_THISCALL(void* self, unsigned base);

}  // namespace

// 0x005F7370, 17 bytes. GVault::LoadResident (0x005F65F0, a tail jump
// that reuses the stack word) on the vault named at 0x008A3A7C.
// Thiscall, one stack word, `ret 0x4`.
unsigned NFS_THISCALL LoadResident_5f7370(void* self, unsigned base) {
    void* const vault = ::nfs::Named<FindByName5eece0Fn>(&::nfs::race::FindByName_5e3e60)(
        self, reinterpret_cast<const char*>(NFS_AT(gameplayCoreVaultName)));
    return ::nfs::Named<Load5f7370Fn>(&::nfs::attrib::GVault_LoadResident)(vault, base);
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005f7370, nfs::race::LoadResident_5f7370);
NFS_DIAGNOSTIC_CODE(0x005f7370, nfs::race::LoadResident_5f7370);
