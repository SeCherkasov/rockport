#include "game/attrib/database/current_database.h"
#include "game/attrib/original_data/owned_record_names.h"
#include "game/attrib/database/database.h"
#include "game/attrib/database/attribute_class.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

namespace nfs::attrib {
void* DefaultValuePtr(unsigned);;
using DefaultValuePtrFn = void*(unsigned);;
}  // namespace nfs::attrib

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::attrib {
EntryCursor* NFS_THISCALL HandleFindCursor(CollectionHandle* self, EntryCursor* result, unsigned key);
unsigned NFS_THISCALL CursorGetCount(EntryCursor* self);
unsigned NFS_THISCALL HandleGetParentCollectionKey(CollectionHandle* self);
void NFS_THISCALL CursorRelease(EntryCursor* self);
void NFS_THISCALL HandleRelease(CollectionHandle* self);
}  // namespace nfs::attrib



// 0x0058AAB0, 530 bytes. Find one row of the frontend tables by the pair that
// names it. cdecl, two stack words, bare `ret`; the answer is a pointer to a
// twelve-byte element, or nought.
//
// sweep22.cpp already reaches this address as `void*(unsigned code, int level)`
// and reads +0x04 and +0x08 of what comes back, which is the same shape the
// body hands out.
//
// Every collection of the class 0x85885722 -- "frontend" -- is walked in turn.
// A collection takes part only when its PARENT collection is the one named
// "carparts", and only when its attribute 0x3B874697 holds the code asked for.
// The rows themselves are the array attribute 0x1002EA65, twelve bytes to an
// element, and the one whose first word is the level asked for is the answer.
//
// Three things here are the original's own and are kept as they stand:
//
//   the handle bound to "carparts" at the top through 0x0051E1A0 is never read.
//   It is bound before the walk and released after it, and binding is not free
//   -- it takes a hold on the collection -- so it stays;
//
//   the hash of "carparts" is computed afresh inside every turn of the walk,
//   next to the parent-key it is compared against, and not once at the top;
//
//   the count of rows is asked again at the end of every turn of the inner
//   loop, through a cursor opened and released each time, rather than being
//   carried; and the element that matches is fetched a SECOND time before it
//   is answered, rather than the pointer already in hand being reused.
//
// The exception frame of the original is not reproduced, the way
// attrib/bind.cpp does not reproduce the frames of the binds this body calls.
// Its writes of the trylevel word go with it.

namespace nfs::attrib {
namespace {

using Handle = ::nfs::attrib::CollectionHandle;
using Cursor = ::nfs::attrib::EntryCursor;

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// All of these are ours already, and the original reaches every one of them by
// address, so every one of them is reached with CodeAt.
//
// 0x00455BC0 Attrib_DatabaseFindClass    thiscall, one stack word.
// 0x00456B00 Attrib_ClassFirstCollectionKey  thiscall, no stack words.
// 0x00456B20 Attrib_ClassNextCollectionKey   thiscall, one stack word.
// 0x00455FD0 Attrib_FindCollection       cdecl, two words, bare `ret`.
// 0x00452380 Attrib_HandleInit           thiscall, three words, `ret 0xC`.
// 0x0051E1A0 bind by key in class 0x85885722, record size 0x5C.
// 0x004546A0 Attrib_HandleGetParentCollectionKey  thiscall, no stack words.
// 0x004546C0 Attrib_HandleFindCursor     thiscall, two words, `ret 0x8`.
// 0x00452D40 Attrib_CursorGetCount       thiscall, no stack words.
// 0x00452BD0 Attrib_CursorRelease        thiscall, no stack words.
// 0x00454810 Attrib_GetValuePtr          thiscall, two words, `ret 0x8`.
// 0x006269B0 Attrib_DefaultValuePtr      cdecl, one word, bare `ret`.
// 0x0045A430 Attrib_HandleRelease        thiscall, no stack words.
// 0x00454640 bStringHash                 cdecl, one word, bare `ret`.
using ParentKeyFn = unsigned NFS_THISCALL(Handle* self);
using FindCursorFn = Cursor* NFS_THISCALL(Handle* self, Cursor* result,
                                          unsigned key);
using CountFn = unsigned NFS_THISCALL(Cursor* self);
using CursorReleaseFn = void NFS_THISCALL(Cursor* self);
using DefaultValueFn = const void*(unsigned width);
using ReleaseFn = void NFS_THISCALL(Handle* self);
using HashFn = unsigned(const char* text);

constexpr unsigned kFrontendClass = 0x85885722u;  // "frontend"
constexpr auto kCarParts = NFS_DATA_LOCATION(carPartsAttributeName);       // "carparts"
constexpr unsigned kCodeKey = 0x3b874697u;
constexpr unsigned kRowsKey = 0x1002ea65u;

// How many values the attribute holds on this handle: a cursor opened on the
// key, asked, and closed again.
unsigned RowCount(Handle* handle) {
    Cursor cursor;
    ::nfs::Named<FindCursorFn>(&::nfs::attrib::HandleFindCursor)(handle, &cursor, kRowsKey);
    const unsigned count = ::nfs::Named<CountFn>(&::nfs::attrib::CursorGetCount)(&cursor);
    ::nfs::Named<CursorReleaseFn>(&::nfs::attrib::CursorRelease)(&cursor);
    return count;
}

const void* Value(Handle* handle, unsigned key, unsigned index,
                  unsigned width) {
    const void* value = handle->ValuePointer(key, static_cast<int>(index));
    if (value == nullptr) {
        value = ::nfs::Named<::nfs::attrib::DefaultValuePtrFn>(&::nfs::attrib::DefaultValuePtr)(width);
    }
    return value;
}

}  // namespace

// 0x0058AAB0.
void* LookupFEPartInfo(unsigned code, int level) {
    Class* const classObject = Database::FindClass(
        CurrentDatabase(), kFrontendClass);
    unsigned key = classObject->FirstCollectionKey();

    Handle carparts;
    CollectionHandle::BindFrontend(
        &carparts, ::nfs::Named<HashFn>(&::nfs::HashString)(Text(NFS_LOCATION_ADDRESS(kCarParts))));

    while (key != 0) {
        Handle entry;
        CollectionHandle::BindFrontend(&entry, key);

        const unsigned parent = ::nfs::Named<HashFn>(&::nfs::HashString)(
            Text(NFS_LOCATION_ADDRESS(kCarParts)));
        if (::nfs::Named<ParentKeyFn>(&::nfs::attrib::HandleGetParentCollectionKey)(&entry) == parent &&
            *static_cast<const unsigned*>(Value(&entry, kCodeKey, 0, 4u)) ==
                code) {
            unsigned index = 0;
            unsigned count = RowCount(&entry);
            while (count != 0) {
                const void* const row = Value(&entry, kRowsKey, index, 0xcu);
                if (*static_cast<const int*>(row) == level) {
                    const void* const answer =
                        Value(&entry, kRowsKey, index, 0xcu);
                    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&entry);
                    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&carparts);
                    return const_cast<void*>(answer);
                }
                ++index;
                count = RowCount(&entry);
                if (index >= count) {
                    break;
                }
            }
        }

        key = classObject->NextCollectionKey(key);
        ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&entry);
    }

    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&carparts);
    return nullptr;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0058aab0, nfs::attrib::LookupFEPartInfo);
NFS_DIAGNOSTIC_CODE(0x0058aab0, nfs::attrib::LookupFEPartInfo);
