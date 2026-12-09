#pragma once

#include <cstddef>

#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#endif

// The named-sequence table: 68 entries in .data at 0x00913F30, twelve bytes
// each, built once at startup and read by hash from then on.
//
// "NIS" is the game's own word, not ours — it is in sixty of the sixty-eight
// entry names (IntroNis01, IntroNisBL07End, EndingNis04). The remaining eight
// are arrests, a flythrough and the garage doors, so the table is wider than
// its name suggests: it is every canned sequence the game can be told to play.

namespace nfs::nis {

// One entry. The name is kept even though nothing looks up by it — the lookup
// at 0x004E0760 compares hashes and nothing else — so it is there to be read
// in a debugger, or it is a leftover.
//
// The middle field is a single bit, not an index, and the same bit appears in
// as many as five entries: IntroNis01, IntroNisBL01, ArrestM01 and ArrestM01b
// all carry 0x00000001. So the bit is a position within some group's mask and
// the group is not in this record — the caller knows which mask it is asking
// about. What picks the group is not settled here.
struct Entry {
    unsigned    hash;  // +0x00  str::Hash(name); the only field ever searched
    unsigned    bit;   // +0x04
    const char* name;  // +0x08
};
static_assert(sizeof(Entry) == 0x0c);
static_assert(alignof(Entry) == 4);
static_assert(offsetof(Entry, hash) == 0x00);
static_assert(offsetof(Entry, bit) == 0x04);
static_assert(offsetof(Entry, name) == 0x08);

inline constexpr unsigned kEntryCount = 68;
using SequenceEntryArray = Entry[kEntryCount];
static_assert(sizeof(SequenceEntryArray) == 0x330);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SequenceEntryArray sequenceEntries __asm__("nisSequenceEntries");
#endif

inline SequenceEntryArray& SequenceEntries() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return sequenceEntries;
#else
    return *reinterpret_cast<SequenceEntryArray*>(NFS_AT(bss_00913F30));
#endif
}

}  // namespace nfs::nis
