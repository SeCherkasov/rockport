#include "game/car/parts/carparttable.h"
#include "core/original_data/shared/objects.h"
#include "core/hook.h"
#include "core/original.h"

// 0x00747BB0 -- where in the whole collection one entry sits.
//
// The three callers are 0x0056F270 and 0x0056F2F0 (ours, frontend/
// renderpools.cpp) and 0x0056F340 (ours, frontend/resolveidtable.cpp), and the
// last of them shows what the answer is for: it fills a table of 0x8B
// half-words with 0xFFFF and then overwrites each with the answer this body
// gives for the entry 0x00747C40 resolved. -1 truncated to a half-word is that
// same 0xFFFF, which is why a miss can be written back without a test.
//
// `this` is the sentinel of a ring of blocks: a block's next is its first word,
// its array of entries is at +0x34 and the number of entries in it at +0x38.
// The ring is walked from `*this` and ends when the walk comes back to the
// sentinel itself, so an empty collection answers -1 without touching anything.
//
// Entries are fourteen bytes apart. That is not a guess: 0x00747C40, which is
// what produces the pointers this body is asked about, steps the same array
// with `imul esi,esi,0xe` at 0x00747CE0. The original divides by fourteen with
// the usual MSVC magic -- `imul` by 0x92492493, add the dividend back, `sar 3`,
// then add the sign bit -- which is signed division truncating toward zero,
// and that is what C++ `/` does on `int`.
//
// The index is checked twice, and both checks matter. Negative means the entry
// lies below this block's array, and `js` sends that on to the next block
// without looking at the count; not below the count means it lies above the
// array, and that goes on as well. A pointer that is not in any block -- a null
// one included, and 0x00747C40 does answer null -- walks the whole ring and
// comes back -1.
//
// The running total is the sum of the counts of the blocks already passed, so
// the answer is an index into the collection and not into the block.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00747BB0, 79 bytes, thiscall (`ret 0x4` -- one stack argument, and ecx is
// read as the sentinel in the first instruction).
int NFS_THISCALL CarPartDatabase_GetPartIndex(void* self, const void* entry) {
    void* block = static_cast<::nfs::copy::Bss_009B26A8*>(self)->next;
    unsigned passed = 0;

    while (block != self) {
        const int difference =
            static_cast<int>(reinterpret_cast<unsigned>(entry) -
                             reinterpret_cast<unsigned>(static_cast<::nfs::car::CarPartTablePrefix*>(block)->parts));
        const int index = difference / 0xe;
        const int count = static_cast<int>(static_cast<::nfs::car::CarPartTablePrefix*>(block)->part_count);

        if (index >= 0 && index < count) {
            return static_cast<int>(passed + static_cast<unsigned>(index));
        }

        passed += static_cast<unsigned>(count);
        block = static_cast<::nfs::car::CarPartTablePrefix*>(block)->next;
    }

    return -1;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00747bb0, nfs::frontend::CarPartDatabase_GetPartIndex);
NFS_DIAGNOSTIC_CODE(0x00747bb0, nfs::frontend::CarPartDatabase_GetPartIndex);
