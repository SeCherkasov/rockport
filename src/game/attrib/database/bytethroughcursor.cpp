#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
EntryCursor* NFS_THISCALL CursorCopy(EntryCursor* self, const EntryCursor* other);
void NFS_THISCALL CursorRelease(EntryCursor* self);
}  // namespace nfs::attrib



// 0x00696180, 207 bytes, thiscall, `ret 0x8` -- the handle in ecx (untouched
// from the entry to the call at 0x006961A2, which takes it as its own `this`)
// and two stack words: where to put the byte and which element of the
// attribute to take. One caller, 0x0069ABF0.
//
// One byte of attribute 0x1F989F01 -- the hash has no name in
// `python3 -m nfsre names` -- read through a cursor the body owns.
//
// The cursor is taken twice. HandleFindCursor answers a cursor by value, so
// MSVC builds one at 0x006961A2, copies it into the one it keeps
// (0x006961B4) and releases the temporary at once (0x006961C2). Both are
// released; there is no path out that leaves either standing.
//
// A cursor standing on nothing (0x006961CF) answers false and writes nothing.
//
// Otherwise the value is chosen the way every reader in this game chooses it:
// the cursor's own +0x0C is the scalar's address and is good only for element
// zero, so a non-zero index with a scalar under the cursor falls through to
// the default (`jne 0x6961f7` at 0x006961E1), and an array -- +0x0C null --
// asks CursorGetValuePtr for the element. Whatever is left null takes the
// shared one-byte default (0x006961F7).
//
// The byte is read BEFORE the release (`mov dl,[eax]` at 0x00696201, release
// at 0x00696214), which is the order that matters: release is what makes the
// collection unreachable.
//
// The MSVC exception frame -- `push -1`, the scope table at 0x0087C080, the
// fs:0 link and the trylevel writes at 0x006961AC, 0x006961BD, 0x0069620C and
// 0x0069622F -- is not reproduced.

namespace nfs::attrib {
namespace {

inline constexpr unsigned kByteKey = 0x1f989f01u;

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using CursorCopyFn = decltype(::nfs::attrib::CursorCopy);
using CursorReleaseFn = decltype(::nfs::attrib::CursorRelease);

bool NFS_THISCALL Attrib_Gen_GenericAccessor_NO_CAR_EFFECT(CollectionHandle* self,
                                               unsigned char* out, int index) {
    EntryCursor found;
    EntryCursor cursor;
    ::nfs::Named<CursorCopyFn>(&::nfs::attrib::CursorCopy)(&cursor,
                                      HandleFindCursor(self, &found, kByteKey));
    ::nfs::Named<CursorReleaseFn>(&::nfs::attrib::CursorRelease)(&found);

    if (!CursorHasEntry(&cursor)) {
        ::nfs::Named<CursorReleaseFn>(&::nfs::attrib::CursorRelease)(&cursor);
        return false;
    }

    void* value = cursor.value;
    if (value != nullptr) {
        // 0x006961E1: the scalar under the cursor answers for element zero
        // and for nothing else.
        if (index != 0) {
            value = nullptr;
        }
    } else {
        value = CursorGetValuePtr(&cursor, index);
    }
    if (value == nullptr) {
        value = DefaultValuePtr(1u);
    }

    *out = *static_cast<const unsigned char*>(value);
    ::nfs::Named<CursorReleaseFn>(&::nfs::attrib::CursorRelease)(&cursor);
    return true;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00696180, nfs::attrib::Attrib_Gen_GenericAccessor_NO_CAR_EFFECT);
NFS_DIAGNOSTIC_CODE(0x00696180, nfs::attrib::Attrib_Gen_GenericAccessor_NO_CAR_EFFECT);
