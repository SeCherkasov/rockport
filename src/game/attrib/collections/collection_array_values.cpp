// Array value publication and cursor lookup, preserving borrowed source storage.
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/instances/attrib.h"

namespace nfs::attrib {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
using CursorReleaseFn = decltype(::nfs::attrib::CursorRelease);
}  // namespace

bool NFS_THISCALL CollectionHandle::ContainsAttribute(
    const CollectionHandle* self, unsigned key) {
    Collection* const collection = self->collection;
    return collection != nullptr && collection->HasAttribute(key);
}

bool CollectionHandle::PrepareArrayWrite(
    CollectionHandle* self, unsigned key, unsigned count) {
    return HandleAddAttribute(self, key, count) || ContainsAttribute(self, key);
}

// Fill an array attribute from a plain array of words.
bool NFS_THISCALL CollectionHandle::WriteWords(
    CollectionHandle* self, unsigned key, const unsigned* source, unsigned count) {
    if (!PrepareArrayWrite(self, key, count)) {
        return false;
    }

    EntryCursor cursor;
    HandleFindCursor(self, &cursor, key);
    for (unsigned index = 0; index < count; ++index) {
        void* value = cursor.value;
        if (value == nullptr) {
            value = CursorGetValuePtr(&cursor, static_cast<int>(index));
        } else if (index != 0) {
            value = nullptr;
        }
        if (value != nullptr) {
            *static_cast<unsigned*>(value) = source[index];
        }
    }
    ::nfs::Named<CursorReleaseFn>(&::nfs::attrib::CursorRelease)(&cursor);
    return true;
}

// The same, over collection references, which are twelve bytes and are copied
// by RefAssign rather than by a store.
bool NFS_THISCALL CollectionHandle::WriteReferences(
    CollectionHandle* self, unsigned key, const CollectionRef* source,
    unsigned count) {
    if (!PrepareArrayWrite(self, key, count)) {
        return false;
    }

    EntryCursor cursor;
    HandleFindCursor(self, &cursor, key);
    for (unsigned index = 0; index < count; ++index) {
        void* value = cursor.value;
        if (value == nullptr) {
            value = CursorGetValuePtr(&cursor, static_cast<int>(index));
        } else if (index != 0) {
            value = nullptr;
        }
        if (value != nullptr) {
            static_cast<CollectionRef*>(value)->AssignFrom(&source[index]);
        }
    }
    ::nfs::Named<CursorReleaseFn>(&::nfs::attrib::CursorRelease)(&cursor);
    return true;
}

// Linear search over the values under a cursor for the one whose second word
// matches. The count is asked for again on every step, which is why it is
// written as a call in the loop condition rather than hoisted: the lookups in
// the body can move the collection.
//
// A slot that resolves to nothing is not skipped -- it is replaced by the
// shared block of zeroes, which is thirty-two bytes wide here, and compared
// like any other.
void* NFS_STDCALL EntryCursor::FindBySecondWord(
    unsigned wanted, EntryCursor* cursor) {
    if (CursorGetCount(cursor) == 0) {
        return nullptr;
    }

    unsigned index = 0;
    do {
        void* value = cursor->value;
        if (value == nullptr) {
            value = CursorGetValuePtr(cursor, static_cast<int>(index));
        } else if (index != 0) {
            value = nullptr;
        }
        if (value == nullptr) {
            value = DefaultValuePtr(0x20);
        }
        if (At<unsigned>(value, 0x4) == wanted) {
            return value;
        }
        ++index;
    } while (index < CursorGetCount(cursor));
    return nullptr;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x004547d0, nfs::attrib::CollectionHandle::ContainsAttribute);
NFS_DIAGNOSTIC_CODE(0x004547d0, nfs::attrib::CollectionHandle::ContainsAttribute);

NFS_BIND_CODE(0x006760e0, nfs::attrib::CollectionHandle::WriteWords);
NFS_DIAGNOSTIC_CODE(0x006760e0, nfs::attrib::CollectionHandle::WriteWords);
NFS_BIND_CODE(0x006763c0, nfs::attrib::CollectionHandle::WriteReferences);
NFS_DIAGNOSTIC_CODE(0x006763c0, nfs::attrib::CollectionHandle::WriteReferences);
NFS_BIND_CODE(0x0069b8a0, nfs::attrib::EntryCursor::FindBySecondWord);
NFS_DIAGNOSTIC_CODE(0x0069b8a0, nfs::attrib::EntryCursor::FindBySecondWord);
