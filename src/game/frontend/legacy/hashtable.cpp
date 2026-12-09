#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

// A table of (hash, value) pairs that arrives as one chunk, is kept sorted by
// hash, and answers lookups by halving. Four words hold it: how many pairs,
// where they start, where the values they point into start, and one more the
// loader fills and nothing here reads.
//
// The search is worth reading slowly, because it is not the textbook one.
// It halves as usual while the span is wide, but once the span is down to two
// or three it stops halving and looks at both ends directly — and only then
// goes back to halving. The original looks at the middle a third time inside
// that narrow test; that comparison cannot fire, because the loop is entered
// only when the middle did not match, and it is left out here.
//
// The comparisons are unsigned. The keys are hashes, so a key past 0x7fffffff
// is ordinary and a signed compare would send the search the wrong way.
//
// The loader relocates as it installs: every value in the table arrives as an
// offset and has the base added to it in place. It reloads the table pointer
// and the base out of the globals on every turn of that loop, because the
// write it just made could have landed on them; that reload is reproduced
// here rather than hoisted, since hoisting it would be a different program
// on a chunk that overlaps its own header.

namespace nfs::frontend {

namespace {

struct Entry {
    unsigned hash;
    unsigned value;
};

// The four words, in the order the loader writes them.
constexpr auto kCount = NFS_DATA_LOCATION(bss_0091CF78);
constexpr auto kBase = NFS_DATA_LOCATION(bss_0091CF7C);
constexpr auto kEntries = NFS_DATA_LOCATION(bss_0091CF80);
constexpr auto kEnd = NFS_DATA_LOCATION(bss_0091CF84);

// The chunk both handlers answer to and ignore anything else.
constexpr unsigned kChunkId = 0x00039000u;

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0056BD10
unsigned HashTable_DropChunk(unsigned* chunk) {
    if (chunk[0] != kChunkId) {
        return 0;
    }
    Global<unsigned>(NFS_LOCATION_ADDRESS(kCount)) = 0;
    Global<unsigned>(NFS_LOCATION_ADDRESS(kBase)) = 0;
    Global<unsigned>(NFS_LOCATION_ADDRESS(kEntries)) = 0;
    Global<unsigned>(NFS_LOCATION_ADDRESS(kEnd)) = 0;
    return 1;
}

// 0x0057E960
unsigned HashTable_TakeChunk(unsigned* chunk) {
    if (chunk[0] != kChunkId) {
        return 0;
    }

    // Everything past the two-word header is addressed from where that header
    // ends, and the three words stored there are offsets from that same place.
    unsigned char* const body = reinterpret_cast<unsigned char*>(chunk) + 8;
    const unsigned origin = reinterpret_cast<unsigned>(body);
    const unsigned count = At<unsigned>(body, 0x4);

    Global<unsigned>(NFS_LOCATION_ADDRESS(kCount)) = count;
    Global<unsigned>(NFS_LOCATION_ADDRESS(kEnd)) = origin + At<unsigned>(body, 0x0);
    Global<unsigned>(NFS_LOCATION_ADDRESS(kEntries)) = origin + At<unsigned>(body, 0x8);
    Global<unsigned>(NFS_LOCATION_ADDRESS(kBase)) = origin + At<unsigned>(body, 0xc);

    for (unsigned index = 0; index < count; ++index) {
        Global<Entry*>(NFS_LOCATION_ADDRESS(kEntries))[index].value += Global<unsigned>(NFS_LOCATION_ADDRESS(kBase));
    }
    return 1;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0056bd10, nfs::frontend::HashTable_DropChunk);
NFS_DIAGNOSTIC_CODE(0x0056bd10, nfs::frontend::HashTable_DropChunk);
NFS_BIND_CODE(0x0057e960, nfs::frontend::HashTable_TakeChunk);
NFS_DIAGNOSTIC_CODE(0x0057e960, nfs::frontend::HashTable_TakeChunk);
