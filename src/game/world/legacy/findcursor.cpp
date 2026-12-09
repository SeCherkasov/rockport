#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
EntryCursor* NFS_THISCALL CursorAssign(EntryCursor* self, const EntryCursor* other);
EntryCursor* NFS_THISCALL CursorCopy(EntryCursor* self, const EntryCursor* other);
EntryCursor* NFS_THISCALL HandleFindCursor(CollectionHandle* self, EntryCursor* result, unsigned key);
bool NFS_THISCALL CursorHasEntry(const EntryCursor* self);
void NFS_THISCALL CursorRelease(EntryCursor* self);
}  // namespace nfs::attrib



// FindCursor, zWorld2.obj.

namespace nfs::world {
// 0x00770B90 and 0x00770C20, 135 bytes each: twins that differ only in the
// key (0x15E6552F and 0xA9402C33). The handle in ecx finds a cursor on the
// key (0x004546C0), a copy of it is assigned into the caller's cursor
// (0x00452B40, 0x00452BE0), both temporaries are released (0x00452BD0), and
// the answer is whether the caller's cursor stands on an entry (0x00452C50).
// Thiscall, `ret 0x4`.
namespace {

using FindCursor770b90Fn = decltype(::nfs::attrib::HandleFindCursor);
using CursorCopy770b90Fn = decltype(::nfs::attrib::CursorCopy);
using CursorAssign770b90Fn = decltype(::nfs::attrib::CursorAssign);
using CursorRelease770b90Fn = decltype(::nfs::attrib::CursorRelease);
using CursorHas770b90Fn = decltype(::nfs::attrib::CursorHasEntry);

inline bool FindInto_770b90(::nfs::attrib::CollectionHandle* self,
                            ::nfs::attrib::EntryCursor* out, unsigned key) {
    ::nfs::attrib::EntryCursor found;
    ::nfs::attrib::EntryCursor copy;
    ::nfs::Named<CursorCopy770b90Fn>(&::nfs::attrib::CursorCopy)(
        &copy, ::nfs::Named<FindCursor770b90Fn>(&::nfs::attrib::HandleFindCursor)(self, &found,
                                                              key));
    ::nfs::Named<CursorAssign770b90Fn>(&::nfs::attrib::CursorAssign)(out, &copy);
    ::nfs::Named<CursorRelease770b90Fn>(&::nfs::attrib::CursorRelease)(&copy);
    ::nfs::Named<CursorRelease770b90Fn>(&::nfs::attrib::CursorRelease)(&found);
    return ::nfs::Named<CursorHas770b90Fn>(&::nfs::attrib::CursorHasEntry)(out);
}

}  // namespace

bool NFS_THISCALL FindCursor_770b90(::nfs::attrib::CollectionHandle* self,
                                    ::nfs::attrib::EntryCursor* out) {
    return FindInto_770b90(self, out, 0x15e6552fu);
}

}  // namespace nfs::world

namespace nfs::world {
bool NFS_THISCALL FindCursor_770c20(::nfs::attrib::CollectionHandle* self,
                                    ::nfs::attrib::EntryCursor* out) {
    return FindInto_770b90(self, out, 0xa9402c33u);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00770b90, nfs::world::FindCursor_770b90);
NFS_DIAGNOSTIC_CODE(0x00770b90, nfs::world::FindCursor_770b90);
NFS_BIND_CODE(0x00770c20, nfs::world::FindCursor_770c20);
NFS_DIAGNOSTIC_CODE(0x00770c20, nfs::world::FindCursor_770c20);
