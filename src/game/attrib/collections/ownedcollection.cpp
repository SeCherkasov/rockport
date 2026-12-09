#include "game/attrib/database/current_database.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/memory/allocation/attribute_allocators.h"
#include "game/memory/legacy/memory.h"
#include "game/attrib/original_data/objects.h"
#include "platform/runtime_cleanup.h"

#include "game/attrib/database/database.h"

// 0x0045A490, 311 bytes, thiscall, `ret 0xC` -- the handle in ecx (`mov
// ebx,ecx` at 0x0045A4A7) and three stack words: the class key, the name of
// the collection to make, and the capacity hint the constructor gets. Six
// call sites, including two in 0x0045BE60.
//
// It gives a handle a collection of its own. C++ callers use the AL result
// as a bool. The native entry also preserves the upper bytes of EAX: they
// come from the incoming exception chain, the duplicate entry, or the new base.
//
// 0x0045A4AF returns true at once for a handle that already owns its data --
// kHandleFlagOwnsData -- without looking at anything else.
//
// Two table lookups follow, and both are FindInTable written out rather than
// called. The first is the class table of the singleton at 0x0090DCBC, and it
// goes through 0x00454DB0 rather than 0x00454CC0: MSVC instantiated FindIndex
// twice and this arm got the copy. The second is the class's own table of
// collections -- the object at +0x08 of the class, plus 0x1C -- through the
// other copy, and it carries one test the first does not: a payload of zero
// counts as absent (0x0045A522). A name that IS there ends the body with
// false (0x0045A526).
//
// Both lookups can leave the class null, and 0x0045A4F4 then reads [0x8]
// through it. That null is PROVED BY A BRANCH -- `xor edi,edi` at 0x0045A4F2
// sits on the taken side of three `je`s -- which is the case GCC is entitled
// to fold away entirely, so the pointer goes through nfs::Opaque. The same
// holds of the collection the allocator may refuse: 0x0045A5A3 reads +0x18
// through it right after 0x0045A58B has proved it null.
//
// The allocation is 0x2C bytes from the current allocator at 0x008F7EA8 with
// a null tag, and it is accounted for first: 0x0090DCD4 is a running total
// and 0x0090DCD0 the high-water mark, raised only when the total passes it
// (`jbe` at 0x0045A555).
//
// The old collection is read out of the handle BEFORE the new one is built
// (0x0045A548) and released AFTER the handle points at the new one
// (0x0045A59E), which is what keeps a handle rebound to its own parent from
// freeing the collection it is about to use.
//
// Native state 0 (0x008CBCF4 -> 0x008CBCEC -> 0x00869E50) returns the
// allocated block through the accounted allocator if construction unwinds.

namespace nfs::attrib {
namespace {

struct OwnedCollectionConstruction {
    Collection* block;
    Class* owner;
    Collection* previous;
    unsigned key;
    unsigned capacity;
    Collection* result = nullptr;
    volatile bool completed = false;
};

void ConstructOwnedCollection(void* payload) {
    auto& operation = *static_cast<OwnedCollectionConstruction*>(payload);
    operation.result = CollectionConstruct(operation.block, operation.owner,
                                          operation.previous, operation.key,
                                          operation.capacity);
    operation.completed = true;
}

void ReleaseUnconstructedCollection(void* payload) {
    const auto& operation = *static_cast<OwnedCollectionConstruction*>(payload);
    if (!operation.completed) {
        memory::AttributeAllocation::FreeAccounted(operation.block, sizeof(Collection));
    }
}

const IndexEntry* ExistingCollection(const IndexTable& collections, unsigned key) {
    if (key == 0u) {
        return nullptr;
    }
    const unsigned index = collections.FindIndex(key);
    if (index >= collections.bucket_count) {
        return nullptr;
    }
    const IndexEntry* const entry = &collections.entries[index];
    const unsigned payload = entry->payload;
    return payload != 0u && payload != reinterpret_cast<unsigned>(entry)
        ? entry : nullptr;
}

unsigned NFS_THISCALL __attribute__((force_align_arg_pointer))
CreateOwnedCollectionEntry(
    CollectionHandle* self, unsigned class_key, unsigned collection_key,
    unsigned capacity_hint) {
    unsigned incomingFrame;
    asm volatile("movl %%fs:0, %0" : "=r"(incomingFrame) : : "memory");
    auto* const flags = reinterpret_cast<volatile unsigned char*>(&self->flags);
    if ((*flags & kHandleFlagOwnsData) != 0) {
        return (incomingFrame & ~0xffu) | 1u;
    }

    void* const described =
        ::nfs::Opaque(IndexTable::Lookup(
            database::ClassTableOf(::nfs::attrib::CurrentDatabase()), class_key));

    IndexTable* const collections =
        database::ClassCollectionTable(described);
    if (const IndexEntry* const duplicate = ExistingCollection(*collections, collection_key)) {
        return reinterpret_cast<unsigned>(duplicate) & ~0xffu;
    }

    // 0x0045A53D: the running total first, the high-water mark only when it
    // has been passed.
    auto& total = *reinterpret_cast<volatile unsigned*>(NFS_AT(data_0090DCD4));
    auto& peak = *reinterpret_cast<volatile unsigned*>(NFS_AT(data_0090DCD0));
    const unsigned updated = total + sizeof(Collection);
    const unsigned oldPeak = peak;
    Collection* const previous = self->collection;
    total = updated;
    if (updated > oldPeak) {
        peak = updated;
    }

    void* const block = ::nfs::memory::Alloc(sizeof(Collection), nullptr);
    OwnedCollectionConstruction operation{static_cast<Collection*>(block),
        static_cast<Class*>(described), previous, collection_key, capacity_hint};
    if (block != nullptr) {
        platform::RunWithRuntimeCleanup(
            ConstructOwnedCollection, ReleaseUnconstructedCollection, &operation);
    }

    self->collection = operation.result;
    if (previous != nullptr) {
        previous->ReleaseReference();
    }

    const unsigned base = static_cast<volatile Collection*>(
        ::nfs::Opaque(self->collection))->base;
    *flags = static_cast<unsigned char>(*flags | kHandleFlagOwnsData);
    static_cast<volatile CollectionHandle*>(self)->base = base;
    return (base & ~0xffu) | 1u;
}

}  // namespace

bool NFS_THISCALL CollectionHandle::CreateOwnedCollection(
    CollectionHandle* self, unsigned class_key, unsigned collection_key,
    unsigned capacity_hint) {
    return static_cast<unsigned char>(CreateOwnedCollectionEntry(
        self, class_key, collection_key, capacity_hint)) != 0u;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0045a490, nfs::attrib::CreateOwnedCollectionEntry);
NFS_DIAGNOSTIC_CODE(0x0045a490, nfs::attrib::CreateOwnedCollectionEntry);
