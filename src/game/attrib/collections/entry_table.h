#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {


// Table entry, 12 bytes.
struct Entry {
    unsigned       key;        // +0x00
    unsigned       payload;    // +0x04  value, pointer or offset — see flags
    unsigned short type_index; // +0x08  index into the database's table of
                               //        value types, at Root() +0x18/+0x20
    unsigned char  probe;      // +0x0a  how far probing may run from this
                               //        bucket. Zero means nothing was ever
                               //        placed here, so a lookup that lands on
                               //        it fails at once without probing. It
                               //        is a property of the bucket, not of
                               //        the slot: whether a slot is occupied is
                               //        decided by payload and flags, never by
                               //        this — see IsOccupied
    unsigned char  flags;      // +0x0b

    Entry* Initialize(unsigned key, unsigned typeKey, unsigned payload,
                      bool rebase, unsigned char flags, unsigned base);
    unsigned ValueSize(unsigned base) const;
};

// How to interpret payload.
inline constexpr unsigned char kFlagOwnsValue    = 0x01;  // the storage is ours to free
inline constexpr unsigned char kFlagArray        = 0x02;  // array, index needed
inline constexpr unsigned char kFlagBaseRelative = 0x10;  // Collection::base-relative
inline constexpr unsigned char kFlagInline       = 0x20;  // value stored in the entry

// An empty slot is marked by payload pointing at the entry itself. An entry
// holding an offset (kFlagBaseRelative) has no pointer there, so the test does
// not apply to it and it counts as occupied outright.
//
// The original inlines this everywhere rather than calling it, sometimes twice
// in a row on the same entry — the doubled compare at 0x0045330C and
// 0x00453311, and again at 0x0045853F and 0x00458547.
inline bool IsOccupied(const Entry* entry) {
    return (entry->flags & kFlagBaseRelative) != 0 ||
           entry->payload != reinterpret_cast<unsigned>(entry);
}

// Left rotation with exactly x86 semantics: the shift count there is masked to
// five bits, so a zero rotation must leave the key as it is instead of turning
// into a shift by 32, which is undefined behaviour in C++.
inline unsigned RotateLeft(unsigned value, unsigned count) {
    return (value >> ((32 - count) & 31)) | (value << (count & 31));
}

// Key of an occupied slot; an empty one has no key. The key being looked up is
// never zero, so an empty slot will not match anything.
inline unsigned EntryKey(const Entry* entry) {
    return IsOccupied(entry) ? entry->key : 0u;
}

// One and a quarter, rounded up to a multiple of four. Written the way the
// original computes it — multiply by twenty, then divide by sixteen — so that
// a bucket count large enough to wrap does the same thing here. Both families
// of table grow by this rule, and so does the insert path of a collection.
inline unsigned GrowBuckets(unsigned bucket_count) {
    return (((bucket_count * 5u * 4u) >> 4) + 3u) & ~3u;
}

// How long a probe run either family tolerates before it rebuilds itself. Both
// are compared against twice the number here, because IndexTable::max_probe is
// shifted up by one; a Collection's is not, and is compared against sixteen
// directly.
inline constexpr unsigned kClassProbeLimit = 16;
inline constexpr unsigned kCollectionProbeLimit = 40;

// The tag the attribute code hands to the allocator when it frees a scalar
// value. It is passed and then dropped — see memory::FreeAccounted.
//
// The address of the original's own string, not a copy of the text: the
// original pushes 0x00893CA0 at 0x00458DE9 and again at 0x00458E4B, and a
// second copy of ours would be a second tag as far as anything that compares
// the pointer is concerned.
inline const char* const kValueDataTag =
    reinterpret_cast<const char*>(NFS_AT(rdata_00893CA0));  // "Attrib::attribute_data"

// The first sixteen bytes of a Collection, which are a hash table in their own
// right. A class carries one of these without the rest of a Collection around
// it — its table of default values, at Class::defaults — and every function on
// the insert path takes this rather than a Collection. That is the original's
// own distinction, not a convenience introduced here: the class constructor
// hands `class + 0x0C` to the very same insert the collection constructor
// hands a whole Collection to.
struct EntryTable {
    Entry*         entries;      // +0x00
    unsigned       bucket_count; // +0x04
    unsigned       count;        // +0x08
    unsigned short max_probe;    // +0x0c  plain, unlike IndexTable's shifted one
    unsigned short rotate;       // +0x0e

    EntryTable* Initialize(unsigned count, unsigned short rotation, unsigned char exactBuckets);
    static EntryTable* NFS_THISCALL __attribute__((naked, noipa))
        InitializeStorage(EntryTable*, unsigned count, unsigned short rotation, unsigned char exactBuckets);
    void Reserve(unsigned buckets);
    void Rehash(Entry* source);
    unsigned FindFreeSlot(unsigned key, unsigned bucket, unsigned* probe);
    bool Insert(unsigned key, unsigned typeKey, unsigned payload, bool rebase,
                unsigned char flags, bool noRehash, unsigned base);
    unsigned FindIndex(unsigned key) const;
    Entry* FindOwnEntry(unsigned key) const;
    unsigned NextOccupiedSlot(unsigned slot) const;
    unsigned NextKey(unsigned index) const;
    unsigned Repair(unsigned home, unsigned hole);
    void* Take(Entry* entry, unsigned base, bool repair);
    void ReleaseEntries();
private:
    struct __attribute__((may_alias)) InitializeParameters {
        unsigned count;
        unsigned short rotation;
        unsigned char unk_06[2];
        unsigned char exactBuckets;
        unsigned char unk_09[3];
    };
    static_assert(offsetof(InitializeParameters, count) == 0);
    static_assert(offsetof(InitializeParameters, rotation) == 4);
    static_assert(offsetof(InitializeParameters, exactBuckets) == 8);
    static_assert(sizeof(InitializeParameters) == 12);
    static EntryTable* __attribute__((noipa, force_align_arg_pointer))
        InitializeArguments(EntryTable*, const volatile InitializeParameters*);
};

static_assert(sizeof(Entry) == 12, "a table entry must be 12 bytes");
static_assert(offsetof(Entry, payload) == 0x04);
static_assert(offsetof(Entry, probe) == 0x0a);
static_assert(offsetof(Entry, flags) == 0x0b);
static_assert(offsetof(EntryTable, entries) == 0x00);
static_assert(offsetof(EntryTable, bucket_count) == 0x04);
static_assert(offsetof(EntryTable, count) == 0x08);
static_assert(offsetof(EntryTable, max_probe) == 0x0c);
static_assert(offsetof(EntryTable, rotate) == 0x0e);
static_assert(sizeof(EntryTable) == 16, "an entry table header must be 16 bytes");

}  // namespace nfs::attrib
