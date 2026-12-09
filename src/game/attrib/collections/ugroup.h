#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::attrib {

struct UGroupVisitor;

// Both UGroup ranges contain sixteen-byte records. Interpretation of the last
// two words belongs to each record's existing node/data owner.
struct __attribute__((may_alias)) UGroupRecord {
    unsigned key;
    unsigned flags;
    unsigned unk_08;
    unsigned payload;
    unsigned ComparisonKey() const;
    // Second-range payload descriptors; these methods do not change record layout.
    UGroupRecord* CopyPayloadFrom(const UGroupRecord* source);
    UGroupRecord* BuildOwnedPayload(const void* data, unsigned size, unsigned held,
                                   unsigned tag, unsigned suffix, unsigned kind);
    void StorePayload(const void* data, unsigned size, unsigned tag);
};

struct UGroupRecordRange {
    UGroupRecord* begin;
    unsigned count;
    UGroupRecord* End() const;
    unsigned LowerBound(UGroupRecord* volatile& cursor, unsigned key) const;
};

enum class UGroupIndexDirection { Ascending, Descending };

// zFoundation's four-word group header. Base bit1 selects an object-relative
// offset measured in sixteen-byte records; upper27 packed bits count range1.
struct __attribute__((may_alias)) UGroup {
    unsigned key;
    unsigned packed;
    union { unsigned secondCount; unsigned field_8; };
    union { unsigned recordBase; unsigned field_c; };

    // Native leaves-first traversal returns the final Leave callback's full word.
    static unsigned NFS_THISCALL __attribute__((noipa, optimize("no-optimize-sibling-calls")))
        WalkLeavesFirst(UGroup* node, UGroupVisitor* visitor);
    // Children-first also writes Enter's AL into the real public visitor word.
    static unsigned NFS_THISCALL __attribute__((naked, noipa))
        WalkChildrenFirst(UGroup* node, UGroupVisitor* visitor);
    UGroupRecord* LocateFirst(unsigned key) const;
    UGroupRecord* LocateSecond(unsigned key) const;
    // Native boundaries borrow the physical incoming cell across publication.
    UGroupRecord* LocateFirstBorrowed(const volatile unsigned& key) const;
    UGroupRecord* LocateSecondBorrowed(const volatile unsigned& key) const;
    // Indexed lookup owns a fresh outgoing key cell borrowed by the search.
    UGroupRecord* LocateFirstIndexed(unsigned key, unsigned index) const;
    UGroupRecord* LocateSecondIndexed(unsigned key, unsigned index) const;
    unsigned FirstUnusedIndex(unsigned key, UGroupIndexDirection direction) const;
    unsigned SecondUnusedIndex(unsigned key, UGroupIndexDirection direction) const;
    UGroupRecord* ResolveFirstIndexed(unsigned key, unsigned index) const;
    UGroupRecord* ResolveSecondIndexed(unsigned key, unsigned index) const;
    UGroupRecord* FirstEnd() const;
    UGroupRecord* SecondEnd() const;
    unsigned CountFirst(const volatile unsigned& keyWord) const;
    unsigned CountSecond(const volatile unsigned& keyWord) const;
    UGroupRecord* FindFirst(unsigned key, unsigned index, unsigned bound) const;
    UGroupRecord* FindSecond(unsigned key, unsigned index, unsigned bound) const;
    UGroupRecord* ResolveFirst(unsigned key, unsigned index, unsigned bound) const;
    UGroupRecord* ResolveSecond(unsigned key, unsigned index, unsigned bound) const;
    UGroup* CopyHeader(const UGroup* source);
    UGroupRecord* AppendFirstSlot();
    UGroupRecord* AppendSecondSlot();
    void ShrinkStorage();
    UGroupRecord* AppendOwnedPayload(const void* data, unsigned size, unsigned held,
                                    unsigned tag, unsigned suffix, unsigned kind);
    UGroupRecord* AppendCopiedPayload(const UGroupRecord* source);
    UGroupRecord* AppendOwnedPayloadCopy(const UGroupRecord* source);
    // Recursive cloning borrows the native source/result cell across allocation.
    UGroup* AppendCloneBorrowed(volatile unsigned& sourceResultWord);
    static UGroup* CloneDetachedBorrowed(const volatile unsigned& sourceWord);
    static UGroup* Create(void* allocator, const volatile unsigned* words);
    static UGroup* Clone(void* allocator, const volatile unsigned& sourceWord);
    void SortFirst();
    void SortSecond();
    bool SortBoth();
    void EraseFirst(UGroupRecord* first, UGroupRecord* last);
    void EraseSecond(const volatile unsigned& firstWord, UGroupRecord* last);
};

static_assert(sizeof(UGroupRecord) == 0x10);
static_assert(offsetof(UGroupRecord, flags) == 4);
static_assert(offsetof(UGroupRecord, payload) == 0x0c);
static_assert(sizeof(UGroup) == 0x10);
static_assert(offsetof(UGroup, packed) == 4);
static_assert(offsetof(UGroup, secondCount) == 8);
static_assert(offsetof(UGroup, recordBase) == 0x0c);

}  // namespace nfs::attrib
