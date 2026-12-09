#include "game/attrib/collections/ugroup.h"

namespace nfs::attrib {
namespace {
unsigned IndexedKey(unsigned key, unsigned index) {
    // The index is deliberately not narrowed: scans wrap as 32-bit words.
    return index == 0xffffffffu ? key : (key & 0xffff0000u) | index;
}

template <bool Second>
UGroupRecord* IndexedRecord(const UGroup* group, unsigned key, unsigned index) {
    // Native pushes a new key argument. This is not the caller's key cell.
    volatile unsigned outgoing = IndexedKey(key, index);
    if constexpr (Second) return group->LocateSecondBorrowed(outgoing);
    return group->LocateFirstBorrowed(outgoing);
}

template <bool Second>
UGroupRecord* RangeEnd(const UGroup* group) {
    if constexpr (Second) return group->SecondEnd();
    return group->FirstEnd();
}

template <bool Second>
unsigned UnusedIndex(const UGroup* group, unsigned key,
                     UGroupIndexDirection direction) {
    const bool descending = direction == UGroupIndexDirection::Descending;
    unsigned index = descending ? 0xffffu : 1u;
    const unsigned step = descending ? 0xffffffffu : 1u;
    for (;;) {
        // Search may publish into the group: keep the preceding end snapshot.
        UGroupRecord* const end = RangeEnd<Second>(group);
        if (IndexedRecord<Second>(group, key, index) == end) return index;
        index += step;
    }
}

template <bool Second>
UGroupRecord* ResolveIndexedRecord(const UGroup* group, unsigned key,
                                  unsigned index) {
    UGroupRecord* const found = IndexedRecord<Second>(group, key, index);
    // Resolution observes the range after the search's possible publication.
    UGroupRecord* const end = RangeEnd<Second>(group);
    if (found == end) return end;
    const unsigned flags = reinterpret_cast<const volatile UGroupRecord*>(found)->flags;
    return (flags & 4u) != 0u ? found : nullptr;
}
}  // namespace

UGroupRecord* UGroup::LocateFirstIndexed(unsigned key, unsigned index) const {
    return IndexedRecord<false>(this, key, index);
}
UGroupRecord* UGroup::LocateSecondIndexed(unsigned key, unsigned index) const {
    return IndexedRecord<true>(this, key, index);
}
unsigned UGroup::FirstUnusedIndex(unsigned key, UGroupIndexDirection direction) const {
    return UnusedIndex<false>(this, key, direction);
}
unsigned UGroup::SecondUnusedIndex(unsigned key, UGroupIndexDirection direction) const {
    return UnusedIndex<true>(this, key, direction);
}
UGroupRecord* UGroup::ResolveFirstIndexed(unsigned key, unsigned index) const {
    return ResolveIndexedRecord<false>(this, key, index);
}
UGroupRecord* UGroup::ResolveSecondIndexed(unsigned key, unsigned index) const {
    return ResolveIndexedRecord<true>(this, key, index);
}
}  // namespace nfs::attrib
