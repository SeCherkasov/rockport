#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
unsigned NFS_THISCALL HandleGetCollectionKey(CollectionHandle* self);
unsigned NFS_THISCALL HandleGetParentCollectionKey(CollectionHandle* self);
void NFS_THISCALL HandleRelease(CollectionHandle* self);
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str



// 0x005E2E70, 369 bytes. thiscall over two stack words, `ret 0x8`, and the
// answer is a byte in al. One caller, 0x005F5B90.
//
// Three objects take part, and all three carry an attrib::CollectionHandle at
// +0x04: the one the call is made on, and the two on the stack. The one the
// call is made on carries one thing more, a pointer at +0x0C to a pointer to a
// name.
//
// The rule it decides is a pair of collection keys read off the second stack
// object's handle as ordinary attributes -- 0x918C796E and 0x857FE432, neither
// of which is in data/hash_names.txt, so they are named here by their hashes
// and nothing else. Each read is the pair every attribute read in this image
// is: 0x00454810, and 0x006269B0 for a block of zeros when the attribute is
// not there.
//
//   the first key must be the first stack object's own collection, and when it
//   is not the answer is no, before anything else is looked at;
//
//   the second key is then tried against the object the call is made on, three
//   ways in turn, and any one of them is yes:
//     it is that object's own collection;
//     the collection it names has, as the first word of its data, a pointer to
//     a name equal to the one at +0x0C -- the comparison is bStrCmp;
//     it is one of that object's ancestors, walking up by
//     HandleGetParentCollectionKey until the walk runs out.
//
// The walk stops early on its own account when the object has no collection at
// all -- a zero key ends it before the first turn.
//
// Two details of the original are kept rather than tidied. The value pointer
// for 0x857FE432 is read through on every one of the four occasions rather
// than held in a variable; and the handle bound for the string comparison
// stays bound across the ancestry walk, which is why the two ways out of the
// walk release it and the early yes at 0x005E2EF4 does not -- there is nothing
// bound yet on that path.
//
// The SEH frame -- `push 0xFFFFFFFF; push 0x00875000; push fs:0` and the
// writes of 0, 1 and -1 to the state word four bytes under it -- is not
// reproduced, as everywhere else in the tree.
//
// Subsystem: not proven, so unknown/. Six of the seven callees are in attrib/,
// which is real evidence and points one way, but the seventh is bStrCmp in the
// string concentrator, there is no vtable slot, and the single caller is not
// ours -- neither of the two witnesses that would settle it exists.

namespace nfs::attrib {
namespace {

// All seven are reached with a plain `call` by the original and all seven are
// ours, so they are reached by address -- CodeAt, not OriginalAt.

// 0x00454810 -- attrib::GetValuePtr. thiscall, key and index on the stack,
// `ret 0x8`.

// 0x006269B0 -- attrib::DefaultValuePtr. cdecl, one word, bare `ret`.
using DefaultValuePtrFn = void*(unsigned size);

// 0x0045A430 -- attrib::HandleRelease. thiscall, nothing on the stack.
using HandleReleaseFn =
    void NFS_THISCALL(::nfs::attrib::CollectionHandle* self);

// 0x00452430 -- attrib::HandleGetCollectionKey.
// 0x004546A0 -- attrib::HandleGetParentCollectionKey.
// Both thiscall with nothing on the stack.
using HandleKeyFn =
    unsigned NFS_THISCALL(::nfs::attrib::CollectionHandle* self);

// 0x00460D20 -- nfs::str::Compare, bStrCmp. cdecl, two words, bare `ret`.
using CompareFn = int(const char* left, const char* right);

constexpr unsigned kHandleAt = 0x04u;
constexpr unsigned kNameAt = 0x0cu;
constexpr unsigned kOuterKey = 0x918c796eu;
constexpr unsigned kInnerKey = 0x857fe432u;

::nfs::attrib::CollectionHandle* HandleOf(void* owner) {
    return reinterpret_cast<::nfs::attrib::CollectionHandle*>(
        static_cast<unsigned char*>(owner) + kHandleAt);
}

// One attribute of a handle, four bytes wide, with the block of zeros standing
// in for an attribute that is not there.
const unsigned* KeyAttribute(::nfs::attrib::CollectionHandle* handle,
                             unsigned key) {
    void* value = handle->ValuePointer(key, 0);
    if (value == nullptr) {
        value = ::nfs::Named<DefaultValuePtrFn>(&::nfs::attrib::DefaultValuePtr)(4u);
    }
    return static_cast<const unsigned*>(value);
}

}  // namespace

// 0x005E2E70.
bool NFS_THISCALL MatchesScopedCollection_5e2e70(void* self, void* outer,
                                                 void* rule) {
    ::nfs::attrib::CollectionHandle* const rule_handle = HandleOf(rule);

    const unsigned* const outer_wanted = KeyAttribute(rule_handle, kOuterKey);
    if (*outer_wanted !=
        ::nfs::Named<HandleKeyFn>(&::nfs::attrib::HandleGetCollectionKey)(HandleOf(outer))) {
        return false;
    }

    const unsigned* const wanted = KeyAttribute(rule_handle, kInnerKey);
    ::nfs::attrib::CollectionHandle* const own = HandleOf(self);
    if (*wanted == ::nfs::Named<HandleKeyFn>(&::nfs::attrib::HandleGetCollectionKey)(own)) {
        return true;
    }

    ::nfs::attrib::CollectionHandle named;
    ::nfs::attrib::CollectionHandle::BindGameplay(&named, *wanted);

    const char* const here =
        *reinterpret_cast<const char* const*>(named.base);
    const char* const mine = *reinterpret_cast<const char* const*>(
        *reinterpret_cast<void* const*>(static_cast<unsigned char*>(self) +
                                        kNameAt));
    if (::nfs::Named<CompareFn>(&::nfs::str::Compare)(here, mine) == 0) {
        ::nfs::Named<HandleReleaseFn>(&::nfs::attrib::HandleRelease)(&named);
        return true;
    }

    unsigned key = ::nfs::Named<HandleKeyFn>(&::nfs::attrib::HandleGetCollectionKey)(own);
    while (key != 0) {
        if (key == *wanted) {
            ::nfs::Named<HandleReleaseFn>(&::nfs::attrib::HandleRelease)(&named);
            return true;
        }

        ::nfs::attrib::CollectionHandle level;
        ::nfs::attrib::CollectionHandle::BindGameplay(&level, key);
        key = ::nfs::Named<HandleKeyFn>(&::nfs::attrib::HandleGetParentCollectionKey)(&level);
        ::nfs::Named<HandleReleaseFn>(&::nfs::attrib::HandleRelease)(&level);
    }

    ::nfs::Named<HandleReleaseFn>(&::nfs::attrib::HandleRelease)(&named);
    return false;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005e2e70, nfs::attrib::MatchesScopedCollection_5e2e70);
NFS_DIAGNOSTIC_CODE(0x005e2e70, nfs::attrib::MatchesScopedCollection_5e2e70);
