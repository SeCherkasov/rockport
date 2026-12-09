#include "core/hook.h"
#include "game/runtime/exit_registry.h"
#include "core/original.h"
#include "game/world/triggers/tunnel_zone_cache.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.


// Static initialization of the tunnel effect's per-view zone cache.

namespace nfs::world {

// 0x00889D60, 24 bytes. Clears 0x009A3A24 and 0x009A3A28 and registers
// the teardown 0x0088EC00. Cdecl, bare `ret`, answers atexit's word.
int Initialise_889d60() {
    TunnelZoneCache::Get().Clear();
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088ec00u));
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00889d60, nfs::world::Initialise_889d60);
NFS_DIAGNOSTIC_CODE(0x00889d60, nfs::world::Initialise_889d60);
