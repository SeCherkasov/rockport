// Local attribute overrides and the two existing keyed word-write profiles.
#include "game/attrib/collections/collection_handle.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"


namespace nfs::attrib {
namespace {
// The cursor 0x005E7210 keeps is a copy of the one HandleFindCursor returns,
// and the returned one is released at once. That is MSVC materialising a
// return by value, and it is what the original does twice.
inline void OpenCopy(EntryCursor* into, CollectionHandle* handle,
                     unsigned key) {
    EntryCursor found;
    CursorCopy(into, HandleFindCursor(handle, &found, key));
    CursorRelease(&found);
}

// The place one value occupies, on either side of the copy.
inline void* PlaceOf(EntryCursor* cursor, unsigned index) {
    if (void* const held = cursor->value) {
        return index != 0u ? nullptr : held;
    }
    return CursorGetValuePtr(cursor, static_cast<int>(index));
}

}  // namespace

using CursorCopyFn = decltype(::nfs::attrib::CursorCopy);
using CursorReleaseFn = decltype(::nfs::attrib::CursorRelease);

EntryCursor* NFS_THISCALL CollectionHandle::MakeAttributeLocal(
    CollectionHandle* self, EntryCursor* result, unsigned key) {
    EntryCursor inherited;
    OpenCopy(&inherited, self, key);

    const EntryCursor* source = &inherited;
    EntryCursor local;
    bool local_open = false;

    if (CursorHasEntry(&inherited) && inherited.owner != self->collection) {
        const unsigned count = CursorGetCount(&inherited);
        if (HandleAddAttribute(self, key, count)) {
            OpenCopy(&local, self, key);
            local_open = true;

            // The original asks the fresh cursor for its owner here and throws
            // the answer away.
            (void)static_cast<const volatile EntryCursor*>(&local)->owner;

            for (unsigned index = 0; index < count; ++index) {
                const unsigned* from =
                    static_cast<const unsigned*>(PlaceOf(&inherited, index));
                if (from == nullptr) {
                    from = static_cast<const unsigned*>(DefaultValuePtr(4));
                }
                if (unsigned* const to =
                        static_cast<unsigned*>(PlaceOf(&local, index))) {
                    *to = *from;
                }
            }

            source = &local;
        }
    }

    ::nfs::Named<CursorCopyFn>(&::nfs::attrib::CursorCopy)(result, source);
    if (local_open) {
        ::nfs::Named<CursorReleaseFn>(&::nfs::attrib::CursorRelease)(&local);
    }
    ::nfs::Named<CursorReleaseFn>(&::nfs::attrib::CursorRelease)(&inherited);
    return result;
}

template <unsigned key>
unsigned char NFS_THISCALL CollectionHandle::WriteLocalWord(
    CollectionHandle* self, const unsigned* source) {
    EntryCursor cursor;
    MakeAttributeLocal(self, &cursor, key);

    unsigned char written = 0;
    if (CursorHasEntry(&cursor)) {
        void* place = cursor.value;
        if (place == nullptr) {
            place = CursorGetValuePtr(&cursor, 0);
        }
        if (place != nullptr) {
            *static_cast<unsigned*>(place) = *source;
            written = 1;
        }
    }
    ::nfs::Named<CursorReleaseFn>(&::nfs::attrib::CursorRelease)(&cursor);
    return written;
}

// These are the complete two native ECX1/RET4 instantiations, not wrappers.
template unsigned char NFS_THISCALL CollectionHandle::WriteLocalWord<0xb0a24adcu>(
    CollectionHandle*, const unsigned*);
template unsigned char NFS_THISCALL CollectionHandle::WriteLocalWord<0xe43b2cccu>(
    CollectionHandle*, const unsigned*);

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005e7210, nfs::attrib::CollectionHandle::MakeAttributeLocal);
NFS_DIAGNOSTIC_CODE(0x005e7210, nfs::attrib::CollectionHandle::MakeAttributeLocal);
NFS_BIND_CODE(0x005e7ff0, nfs::attrib::CollectionHandle::WriteLocalWord<0xb0a24adcu>);
NFS_DIAGNOSTIC_CODE(0x005e7ff0, nfs::attrib::CollectionHandle::WriteLocalWord<0xb0a24adcu>);
NFS_BIND_CODE(0x005e8070, nfs::attrib::CollectionHandle::WriteLocalWord<0xe43b2cccu>);
NFS_DIAGNOSTIC_CODE(0x005e8070, nfs::attrib::CollectionHandle::WriteLocalWord<0xe43b2cccu>);
