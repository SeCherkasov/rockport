#include "game/attrib/instances/attrib.h"

#include "core/hook.h"
#include "core/original.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL CursorRelease(EntryCursor* self);
}  // namespace nfs::attrib

// The remaining generic writer adds one attribute, resolves the requested index,
// writes a word when a place exists, then releases the cursor. Its opaque
// receiver still carries a CollectionHandle pointer at +0x08. The two local
// keyed-word override operations now belong to CollectionHandle.

namespace nfs::attrib {
namespace {

template <class T>
inline T At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

// Resolve the indexed destination, retaining the existing inline-value policy.
inline void* PlaceOf(EntryCursor* cursor, int index) {
    if (void* const held = cursor->value) {
        return index != 0 ? nullptr : held;
    }
    return CursorGetValuePtr(cursor, index);
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using CursorReleaseFn = decltype(::nfs::attrib::CursorRelease);

// The body of 0x5E7550 -- and of 0x5E74C0 and 0x5E75E0 next to it, which
// band005d83e0.cpp replaces on its own: make room for the attribute, find it,
// and put the caller's value where it belongs.
template <class T>
inline void PutAttribute(void* self, unsigned key, const T* source, int index) {
    CollectionHandle* const handle = At<CollectionHandle*>(self, 0x08);
    HandleAddAttribute(handle, key, 1);

    EntryCursor cursor;
    HandleFindCursor(handle, &cursor, key);
    if (void* const place = PlaceOf(&cursor, index)) {
        *static_cast<T*>(place) = *source;
    }
    ::nfs::Named<CursorReleaseFn>(&::nfs::attrib::CursorRelease)(&cursor);
}

}  // namespace

// 0x5E7550 -- four bytes, key from the caller. Its twin at 0x5E74C0 is the
// same body and its neighbour at 0x5E75E0 the same again one byte wide; both
// are replaced in band005d83e0.cpp (SetWord_5e74c0, SetByte_5e75e0).
void NFS_THISCALL PutWord_5e7550(void* self, unsigned key,
                                 const unsigned* source, int index) {
    PutAttribute<unsigned>(self, key, source, index);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005e7550, nfs::attrib::PutWord_5e7550);
NFS_DIAGNOSTIC_CODE(0x005e7550, nfs::attrib::PutWord_5e7550);
