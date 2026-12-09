#include "game/attrib/database/current_database.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/database/database.h"
#include "game/attrib/database/attribute_entries.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib



// ClassRelease, zAttribSys.obj.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0045A060, 42 bytes. Releases an attribute class: counts above one are
// decremented; one and zero clear the count and queue the class for
// destruction on the database's class queue (+0x44 of the root at +4 of
// 0x0090DCBC) through Attrib_QueueClassForDestroy 0x00459FD0 (cdecl).
// Unsigned jbe at 0x0045A066. thiscall, ret.

void NFS_THISCALL ClassRelease_45a060(void* self) {
    const unsigned count = At<unsigned>(self, 0x4);
    if (count > 1) {
        At<unsigned>(self, 0x4) = count - 1;
        return;
    }
    At<unsigned>(self, 0x4) = 0;
    char* const root = At<char*>(::nfs::attrib::CurrentDatabase(), 0x4);
    QueueForDestroy(self, reinterpret_cast<List*>(root + database::kClassQueue));
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0045a060, nfs::attrib::ClassRelease_45a060);
NFS_DIAGNOSTIC_CODE(0x0045a060, nfs::attrib::ClassRelease_45a060);
