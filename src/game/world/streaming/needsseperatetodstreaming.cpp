#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
int CompareNoCase(const char* left, const char* right);
}  // namespace nfs::str



// NeedsSeperateTODStreamingFile, zWorld2.obj.

namespace nfs::world {
// 0x00768C60, 49 bytes. NeedsSeperateTODStreamingFile: whether the name
// equals, ignoring case (bStrICmp 0x00460DD0, cdecl), the string at
// 0x008B5BEC or the one at 0x008B5BE4. Cdecl, bare `ret`.
using NeedsTod768c60CompareFn = int(const char* a, const char* b);

bool NeedsSeperateTODStreamingFile_768c60(const char* name) {
    if (::nfs::Named<NeedsTod768c60CompareFn>(&::nfs::str::CompareNoCase)(
            name, reinterpret_cast<const char*>(NFS_AT(rdata_008B5BEC))) == 0) {
        return true;
    }
    return ::nfs::Named<NeedsTod768c60CompareFn>(&::nfs::str::CompareNoCase)(
               name, reinterpret_cast<const char*>(NFS_AT(rdata_008B5BE4))) == 0;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00768c60, nfs::world::NeedsSeperateTODStreamingFile_768c60);
NFS_DIAGNOSTIC_CODE(0x00768c60, nfs::world::NeedsSeperateTODStreamingFile_768c60);
