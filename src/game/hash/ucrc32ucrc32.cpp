#include <stdarg.h>
#include "core/hash.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/string/string.h"
#include "game/hash/ucrc32.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs



// UCrc32_UCrc32, zAI.obj.

namespace nfs::sweep06 {

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using HashStringFn = decltype(::nfs::HashString);

// 0x004023C0, thiscall, one stack argument, `ret 0x4`: hashes the text with
// the game's string hash (0x005CC240, a duplicate body of the same function
// already restored as nfs::HashString) into the object's first field and
// returns the object.
void* NFS_THISCALL UCrc32_UCrc32(void* self, const char* text) {
    auto* const uCrc32 = static_cast<::nfs::hash::UCrc32*>(self);
    uCrc32->field_0 = ::nfs::Named<HashStringFn>(&::nfs::HashString)(text);
    return self;
}

}  // namespace nfs::sweep06

NFS_BIND_CODE(0x004023c0, nfs::sweep06::UCrc32_UCrc32);
NFS_DIAGNOSTIC_CODE(0x004023c0, nfs::sweep06::UCrc32_UCrc32);
NFS_BIND_CODE(0x00402410, nfs::sweep06::UCrc32_UCrc32);
NFS_DIAGNOSTIC_CODE(0x00402410, nfs::sweep06::UCrc32_UCrc32);
