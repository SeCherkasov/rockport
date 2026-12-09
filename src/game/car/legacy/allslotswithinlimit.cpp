#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib



// AllSlotsWithinLimit, zPhysics.obj.

namespace nfs::car {
// 0x00678700, 38 bytes. Whether all seven junkman slots of the handle are
// within their limits (0x006785A0, cdecl, handle then slot); stops at the
// first that is not. Cdecl, bare `ret`.
using Slots678700WithinFn = bool(void* handle, unsigned slot);

bool AllSlotsWithinLimit_678700(void* handle) {
    for (unsigned slot = 0; static_cast<int>(slot) < 7; ++slot) {
        if (!::nfs::CodeAt<Slots678700WithinFn>(0x006785a0u)(handle, slot)) {
            return false;
        }
    }
    return true;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00678700, nfs::car::AllSlotsWithinLimit_678700);
NFS_DIAGNOSTIC_CODE(0x00678700, nfs::car::AllSlotsWithinLimit_678700);
