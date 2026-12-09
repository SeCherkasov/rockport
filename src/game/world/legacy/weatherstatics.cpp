#include "game/world/parameters/parameteraccessor.h"
#include "core/opaque.h"
#include "core/hook.h"
#include "game/runtime/exit_registry.h"
#include "core/original.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
void* NFS_THISCALL ConstructNamed_75e850(void* self, const void* name);
}  // namespace nfs::world



// Static initialisers of two named objects, "Rain" and "Clouds" (entries
// 12 and 13 of the initialiser table 0x008EAFEC), built through the
// zWorld.obj constructor 0x0075E850 (world/constructnamed.cpp). Nothing
// but their teardowns reads the objects; placement is by content.

namespace nfs::world {
namespace {

// 0x0075E850 -- ConstructNamed, object in ecx, the name on the stack,
// `ret 4`.
using ConstructNamed88c5b0Fn = void* NFS_THISCALL(void* self,
                                                  const void* name);

}  // namespace

// 0x0088C5B0, 27 bytes. 0x009B2A90 built named "Rain" (0x008B5874),
// teardown 0x0088EDD0 registered. Cdecl, bare `ret`, answers atexit's
// word.
int Initialise_88c5b0() {
    ::nfs::Named<ConstructNamed88c5b0Fn>(&::nfs::world::ConstructNamed_75e850)(
        reinterpret_cast<void*>(NFS_AT(bss_009B2A90)),
        reinterpret_cast<const void*>(NFS_AT(rdata_008B5874)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        [] { Destroy_75a650(OpaqueAt<void>(NFS_AT(bss_009B2A90))); });
}

// 0x0088C5D0, 27 bytes. 0x009B0C3C built named "Clouds" (0x008B587C),
// teardown 0x0088EDE0 registered. Cdecl, bare `ret`, answers atexit's
// word.
int Initialise_88c5d0() {
    ::nfs::Named<ConstructNamed88c5b0Fn>(&::nfs::world::ConstructNamed_75e850)(
        reinterpret_cast<void*>(NFS_AT(bss_009B0C3C)),
        reinterpret_cast<const void*>(NFS_AT(rdata_008B587C)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        [] { Destroy_75a650(OpaqueAt<void>(NFS_AT(bss_009B0C3C))); });
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0088c5b0, nfs::world::Initialise_88c5b0);
NFS_DIAGNOSTIC_CODE(0x0088c5b0, nfs::world::Initialise_88c5b0);
NFS_BIND_CODE(0x0088c5d0, nfs::world::Initialise_88c5d0);
NFS_DIAGNOSTIC_CODE(0x0088c5d0, nfs::world::Initialise_88c5d0);
