#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep01 {
void* NFS_THISCALL LookupInLists_681340(void* self, unsigned key);
}  // namespace nfs::sweep01



// The circular list of sorted key tables at 0x0092C5B8, asked by key from
// the vehicle render and fragment connections and the tractor hitch.

namespace nfs::world {

// 0x006813B0, 20 bytes. The value under `key` in the lists at 0x0092C5B8,
// through their lookup 0x00681340 (thiscall, one word; `ret 4`), whose
// answer comes back. Cdecl, bare `ret`.
using Lookup6813b0Fn = void* NFS_THISCALL(void* lists, unsigned key);

void* Lookup_6813b0(unsigned key) {
    return ::nfs::Named<Lookup6813b0Fn>(&::nfs::sweep01::LookupInLists_681340)(
        reinterpret_cast<void*>(NFS_AT(bss_0092C5B8)), key);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x006813b0, nfs::world::Lookup_6813b0);
NFS_DIAGNOSTIC_CODE(0x006813b0, nfs::world::Lookup_6813b0);
