#pragma once

#include "game/attrib/collections/entry_table.h"

namespace nfs::attrib {

struct Class;
struct CollectionHeader;
struct CollectionHandle;
struct EntryCursor;

// Attribute collection. An open-addressing hash table; collections are linked
// into a chain through parent, and lookup walks it bottom-up — this is what
// gives inheritance of settings.
struct Collection {
    Entry*      entries;      // +0x00
    unsigned    bucket_count; // +0x04  divisor used when computing the index
    unsigned    count;        // +0x08  live entries, incremented once per
                              //        insert at 0x00457EA9. The same field
                              //        as IndexTable's, at the same offset,
                              //        which is what the guess used to be
    unsigned short max_probe; // +0x0c  the longest probe run in the table, and
                              //        unlike IndexTable's it is a plain word:
                              //        no shift, no ownership bit. Compared
                              //        against 16 at 0x00457EAA — the same
                              //        limit the table of classes uses, while
                              //        the tables of collections allow 40
    unsigned short rotate;    // +0x0e  how many bits to rotate the key by
    Collection* parent;       // +0x10
    void*       owner_class;  // +0x14  the class object this belongs to; see
                              //        RefGetClass and FindEntry's fallback
    unsigned    base;         // +0x18  address of the instance data this
                              //        collection describes; offsets with
                              //        kFlagBaseRelative are added to it
    unsigned    ref_count;    // +0x1c  handles hold a reference, freed at zero
    unsigned    name_key;     // +0x20  hash of this collection's own name
    unsigned    data_owner;   // +0x24  who owns the instance data at base.
                              //        Null means this collection does, and
                              //        its destructor frees the block; other-
                              //        wise the data is borrowed and only this
                              //        pointer is handed back. Which of the
                              //        two it is also decides what a handle on
                              //        the collection is allowed to do — see
                              //        kHandleFlagOwnsData.
    unsigned    unknown_28;   // +0x28  written at creation, from an argument
                              //        that may be null, and never read again
                              //        anywhere in the image

    Collection* Initialize(Class* owner, Collection* parent, unsigned key,
                           unsigned capacityHint);
    Collection* InitializeFromData(const CollectionHeader* header, unsigned* dataOwner);
    // Native release reply: held collection word or the deferred queue reply.
    unsigned ReleaseReference();
    bool HasAttribute(unsigned key);
    bool AddAttribute(unsigned key, unsigned elementCount);
    bool RemoveAttribute(unsigned key);
    static bool CopyAttributeValue(Collection* destination, unsigned key,
                                   Collection* source);
    static void CopyAllAttributes(Collection* destination, CollectionHandle* handle,
                                  Collection* source, bool walkParents);
    unsigned NextKey(unsigned key, bool* phase) const;
    // Replace the parent named by a key; native reply is the installed parent.
    static Collection* NFS_THISCALL __attribute__((naked, noipa))
        SetParentByKey(Collection* receiver, unsigned key);
    void ReleaseValues();
    void DestroyValues();
    void Destroy();
    static void Delete(Collection* collection);
    static unsigned Key(const Collection* collection) __attribute__((noipa, force_align_arg_pointer));
    static unsigned __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        KeyStorage(const Collection*);
    static EntryCursor* FindCursor(Collection* receiver, EntryCursor* result,
                                   CollectionHandle* handle, unsigned key);
    static Entry* FindEntry(Collection* receiver, unsigned key, Collection** owner);
    static void* ValuePointer(Collection* receiver, unsigned key, int index);

private:
    static Collection* __attribute__((noipa, force_align_arg_pointer))
        SetParentFromKeyStorage(Collection* receiver, const volatile unsigned* key);
};

// A Collection seen as the table it starts with.
inline EntryTable* TableOf(Collection* collection) {
    return reinterpret_cast<EntryTable*>(collection);
}

static_assert(offsetof(Collection, bucket_count) == 0x04);
static_assert(offsetof(Collection, rotate) == 0x0e);
static_assert(offsetof(Collection, parent) == 0x10);
static_assert(offsetof(Collection, base) == 0x18);
static_assert(offsetof(Collection, ref_count) == 0x1c);
static_assert(offsetof(Collection, name_key) == 0x20);
static_assert(offsetof(Collection, data_owner) == 0x24);
static_assert(sizeof(Collection) == 0x2c, "a collection must be 44 bytes");
static_assert(offsetof(EntryTable, bucket_count) == offsetof(Collection, bucket_count));
static_assert(offsetof(EntryTable, count) == offsetof(Collection, count));
static_assert(offsetof(EntryTable, max_probe) == offsetof(Collection, max_probe));
static_assert(offsetof(EntryTable, rotate) == offsetof(Collection, rotate));

}  // namespace nfs::attrib
