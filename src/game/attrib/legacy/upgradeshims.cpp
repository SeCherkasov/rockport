#include "game/attrib/instances/attrib.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
unsigned NFS_STDCALL MakeUniqueCollectionKey(unsigned classKey,
                                             const char* prefix, bool rehash);
}  // namespace nfs::attrib



// Two shims that hand a handle's class key on to a pair of much larger
// functions, and nothing else of their own.
//
// Both are thiscall on a CollectionHandle with two stack arguments and end on
// `ret 0x8`; both are reached from exactly the same two places -- 0x00677B85
// and 0x00677D7C for the first, 0x00677B8D and 0x00677D84 for the second --
// and in both places they are called one after the other, the first one's
// answer becoming the second one's first stack argument. The names those two
// callers pass are "junk_upgrade" and "part_upgrade", and 0x00455C40, which
// holds the only format string in sight, builds a name out of "%s_%08x", so
// the pair is how an upgrade slot's collection is named and then bound.
//
// The class key is the first word of the class the handle's collection
// belongs to (`collection->owner_class`, then its own key at zero), or nought
// when there is no class to read it from.
//
// What the two callees do with it beyond that is not read here and is not
// claimed: these bodies forward, and the shape of the forwarding is the whole
// of what they are.

namespace nfs::attrib {
namespace {

template <class T>
inline T At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(base) + offset);
}

}  // namespace

// 0x00456D40.
//
// The collection at four is read without a guard -- the original dereferences
// it at the first instruction -- and only the class behind it is allowed to be
// absent, in which case the key handed on is nought.
unsigned NFS_THISCALL CollectionHandle::MakeUpgradeKey(CollectionHandle* self,
    const char* name, unsigned index) {
    const void* const owner = At<const void*>(self->collection, 0x14);
    const unsigned class_key = owner != nullptr ? At<unsigned>(owner, 0x00) : 0u;
    return MakeUniqueCollectionKey(class_key, name,
                                   static_cast<unsigned char>(index) != 0);
}

// 0x0045BE60.
//
// The same key, and an index shifted by two counts read out of the same place:
// the number of default entries the class holds and the number of entries the
// collection holds. Both callers pass an index of nought, so the shift is the
// whole of the index in practice.
//
// The collection is guarded for the shift (0x0045BE63) and then dereferenced
// UNGUARDED for the class (0x0045BE78) -- on the path where the branch above
// has just proved it null, that load reads address 0x14. The original does
// exactly that, so the barrier is there to keep GCC from folding the load into
// the branch that proved the pointer null and dropping the arm along with it.
bool NFS_THISCALL CollectionHandle::BindUpgradeKey(CollectionHandle* self,
    unsigned name, unsigned index) {
    const Collection* const collection = self->collection;

    unsigned shift = 0;
    if (collection != nullptr) {
        const Class* const owner =
            static_cast<const Class*>(At<void*>(collection, 0x14));
        shift = At<unsigned>(owner->self, 0x14) + collection->count;
    }

    const void* const owner =
        At<const void*>(::nfs::Opaque(collection), 0x14);
    const unsigned class_key = owner != nullptr ? At<unsigned>(owner, 0x00) : 0u;

    // The two retail callers (0x677B8D and 0x677D84) discard the return.
    return CreateOwnedCollection(self, class_key, name, index + shift);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00456d40, nfs::attrib::CollectionHandle::MakeUpgradeKey);
NFS_DIAGNOSTIC_CODE(0x00456d40, nfs::attrib::CollectionHandle::MakeUpgradeKey);
NFS_BIND_CODE(0x0045be60, nfs::attrib::CollectionHandle::BindUpgradeKey);
NFS_DIAGNOSTIC_CODE(0x0045be60, nfs::attrib::CollectionHandle::BindUpgradeKey);
