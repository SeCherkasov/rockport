#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
Collection* FindCollection(unsigned class_key, unsigned collection_key);
CollectionHandle* NFS_THISCALL HandleInit(CollectionHandle* self, Collection* collection, unsigned unknown_0c, void* unknown_00);
unsigned NFS_THISCALL HandleGetCollectionKey(CollectionHandle* self);
unsigned NFS_THISCALL HandleGetParentCollectionKey(CollectionHandle* self);
void NFS_THISCALL HandleRelease(CollectionHandle* self);
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib



// Whether one gameplay collection stands under another.
//
// 0x005E5220 is asked this by all six of the gatherers at 0x005F3D90 through
// 0x005F4510 -- attrib/gathercollectionsofclass.cpp,
// nfs::shape37::GatherCollectionsOfClass -- once for every export of a loaded
// attribute file whose type key is the hash of "Attrib::CollectionLoadData".
// The first handle is the collection just bound, the second is the one the
// gatherer's class was bound to, and the answer says whether the first is the
// second or descends from it.
//
// The class walked is 0x5CEA9D46, "gameplay", the same one
// attrib/gameplaycount.cpp records for 0x005E5330 -- the other question the
// same six gatherers ask about the same export.
//
// Two things are worth writing down.
//
// The guard at the top reads attribute 0x3E9156CA of the candidate as a single
// byte and answers false when it is set, before any walking happens at all.
// The read is the pair every attribute read in this image is: 0x00454810, and
// 0x006269B0 for a block of zeros when the attribute is not there. The hash is
// not in data/hash_names.txt, so the attribute is named here by its hash and
// nothing else.
//
// Each level of the walk is CollectionHandle::BindGameplay written out where
// MSVC inlined it: find the collection of class 0x5CEA9D46 under the key,
// initialise a handle over it, and put the eight-byte block of defaults under
// a handle that came back without a base. attrib/bind.cpp has the same three
// steps as a function, and 0x005E2580 is exactly them.
//
// The SEH frame of the original -- `push 0xFFFFFFFF; push 0x008751B0; push
// fs:0` at the top, and the writes of 0, 1 and -1 to the state word four bytes
// under it -- is not reproduced. Its only job is to release the handle on a
// throw this build cannot produce; the module is built -fno-exceptions.
//
// cdecl, two handles, bare `ret`; the answer is a byte in al.

namespace nfs::attrib {
namespace {

// Every one of these is reached with a plain `call` by the original and every
// one of them is ours, so they are reached by address rather than by name --
// CodeAt, not OriginalAt.

// 0x00454810 -- attrib::GetValuePtr. thiscall on the handle, key and index on
// the stack, `ret 0x8`.

// 0x006269B0 -- attrib::DefaultValuePtr. cdecl, one word, bare `ret`; the
// answer is the block of zeros at 0x009205E0 whatever the size.
using DefaultValuePtrFn = void*(unsigned size);

// 0x00455FD0 -- attrib::FindCollection. cdecl, two words, bare `ret`.
using FindCollectionFn = ::nfs::attrib::Collection*(unsigned class_key,
                                                    unsigned collection_key);

// 0x00452380 -- attrib::HandleInit. thiscall, three stack words, `ret 0xC`.
using HandleInitFn = ::nfs::attrib::CollectionHandle* NFS_THISCALL(
    ::nfs::attrib::CollectionHandle* self,
    ::nfs::attrib::Collection* collection, unsigned unknown_0c,
    void* unknown_00);

// 0x0045A430 -- attrib::HandleRelease. thiscall, nothing on the stack.
using HandleReleaseFn =
    void NFS_THISCALL(::nfs::attrib::CollectionHandle* self);

// 0x00452430 -- attrib::HandleGetCollectionKey.
// 0x004546A0 -- attrib::HandleGetParentCollectionKey.
// Both thiscall with nothing on the stack.
using HandleKeyFn =
    unsigned NFS_THISCALL(::nfs::attrib::CollectionHandle* self);

constexpr unsigned kGameplayClass = 0x5cea9d46u;
constexpr unsigned kGuardAttribute = 0x3e9156cau;

}  // namespace

// 0x005E5220.
bool BelongsUnderCollection_5e5220(::nfs::attrib::CollectionHandle* candidate,
                                   ::nfs::attrib::CollectionHandle* wanted) {
    const unsigned char* guard = static_cast<const unsigned char*>(
        candidate->ValuePointer(kGuardAttribute, 0));
    if (guard == nullptr) {
        guard = static_cast<const unsigned char*>(
            ::nfs::Named<DefaultValuePtrFn>(&::nfs::attrib::DefaultValuePtr)(1u));
    }
    if (*guard != 0) {
        return false;
    }

    unsigned key = ::nfs::Named<HandleKeyFn>(&::nfs::attrib::HandleGetParentCollectionKey)(candidate);
    while (key != 0) {
        ::nfs::attrib::CollectionHandle level;
        ::nfs::Named<HandleInitFn>(&::nfs::attrib::HandleInit)(
            &level,
            ::nfs::Named<FindCollectionFn>(&::nfs::attrib::FindCollection)(kGameplayClass, key),
            0u, nullptr);
        if (level.base == 0) {
            level.base = reinterpret_cast<unsigned>(
                ::nfs::Named<DefaultValuePtrFn>(&::nfs::attrib::DefaultValuePtr)(8u));
        }

        // The wanted key is asked for first on every turn, as the original
        // asks it -- `mov ecx,ebp; call 0x452430` at 0x005E52C6, before the
        // one for the level.
        const unsigned target =
            ::nfs::Named<HandleKeyFn>(&::nfs::attrib::HandleGetCollectionKey)(wanted);
        if (::nfs::Named<HandleKeyFn>(&::nfs::attrib::HandleGetCollectionKey)(&level) == target) {
            ::nfs::Named<HandleReleaseFn>(&::nfs::attrib::HandleRelease)(&level);
            return true;
        }

        key = ::nfs::Named<HandleKeyFn>(&::nfs::attrib::HandleGetParentCollectionKey)(&level);
        ::nfs::Named<HandleReleaseFn>(&::nfs::attrib::HandleRelease)(&level);
    }
    return false;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005e5220, nfs::attrib::BelongsUnderCollection_5e5220);
NFS_DIAGNOSTIC_CODE(0x005e5220, nfs::attrib::BelongsUnderCollection_5e5220);
