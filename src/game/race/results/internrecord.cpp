#include "game/memory/runtime_memory.h"
#include "game/containers/partition_sort.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/race/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* NFS_THISCALL TakeShared_5d6430(void* self);
}  // namespace nfs::stl



// 0x005D84E0, 381 bytes. thiscall, one stack word, `ret 0x4`; the answer is
// the address of the slot. Retail callers: 0x005D86B0 and 0x005D8800.
//
// It puts one record into the open-addressed table the object carries, and
// keeps a copy of the record's name in an arena of its own. The table is the
// one nfs::expr::ProbeSlot_5cd2d0 walks -- expr/support.cpp describes it and
// the record together -- and this is the insert that goes with that probe:
//
//   this +0x00  the slots, sixteen bytes each
//        +0x04  one less than how many there are; a power of two less one, so
//               the field doubles as the wrapping mask
//        +0x08  how many are filled
//        +0x0C  the sum of how far each filled slot sits from the slot its
//               hash names -- the total probe length
//        +0x10  the arena: a vector of four-byte pointers to reference
//               counted blocks
//
//   record +0x00, +0x04  the key pair
//          +0x08         the hash
//          +0x0C         the name, and a null there means the empty string at
//                        0x00890978
//
//   slot   +0x00, +0x04, +0x08  the record's three words, written in the
//                               original's order: +0x04, +0x08, +0x00
//          +0x0C  the name, and a null there means the slot is empty -- which
//                 is the test both the probe and this use
//
// A probe that lands on a filled slot means the record is already there, and
// the address of it is all the caller gets; nothing below runs. Everything
// else is the filling of an empty one.
//
//   the arena. A block is 0x1000 bytes: the reference count at +0x00, how many
//   bytes are spent at +0x04, and 0xFF8 bytes of characters from +0x08. The
//   vector of them is SORTED on every insert -- 0x005D6190,
//   PartitionSort::SortSharedBlocks over four-byte elements -- and only
//   then walked for the first block with room for the name and its
//   terminator. The sort is the original's and is not an optimisation to be
//   dropped: which block the walk stops on depends on it;
//
//   a walk that runs off the end takes a fresh block: 0x005D6430 hands one
//   out through a holder in the frame with a count of one, 0x005D78B0 pushes
//   the holder onto the vector and takes the count to two, and the frame's own
//   reference is then dropped -- and the block freed through 0x00652B00 if
//   that took the count to nought, which it does not while the vector holds
//   it. The block used is then the last of the vector;
//
//   the name is copied in, terminator included, and the block's spent count
//   grows by exactly the length plus one. Nothing checks that the copy fits a
//   second time: the walk above is the only guard;
//
//   the bookkeeping. The filled count goes up by one, and the probe length by
//   how far this slot sits from the one the hash names -- `(index - (hash &
//   mask)) & mask`, which is the wrapped distance. When the count passes two
//   thirds of twice the mask -- MSVC wrote the division by three as a multiply
//   by 0xAAAAAAAB and a shift -- the counter at 0x0091DFC4 goes up. The table
//   is not grown here; something else reads that counter.
//
// The exception frame -- `push -1; push 0x00874AD8; push fs:0` and the
// trylevel walked -1 -> 0 around the holder -- is not reproduced, nor is
// MSVC's habit of borrowing the argument's slot to keep the slot offset in.
//
// The two byte loops are the original's own, spelled out rather than called:
// the length of the name and the copy of it. GCC recognises both and reaches
// for the runtime, where the original calls nothing, so this file is built
// -fno-builtin -- see cmake/band_A.cmake, and CMakeLists.txt for the five that
// were there
// before it.
//
// Subsystem: not proven, so unknown/. Of the five callees only 0x005CD2D0 is
// outside a concentrator, and one witness is not two: the sort, the vector
// push and the shared node are stl/ and the free is msvc/. Of the two callers
// one is not ours and the other is itself in unknown/, and this body is in no
// vtable.

namespace nfs::race {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

// std::vector, as the rest of stl/ spells it.
struct Vector {
    void*          allocator;  // +0x00  never read
    unsigned char* first;      // +0x04
    unsigned char* last;       // +0x08
    unsigned char* end;        // +0x0c
};

// 0x005CD2D0 -- nfs::expr::ProbeSlot_5cd2d0. thiscall, one stack word.
using ProbeFn = unsigned NFS_THISCALL(void* self, const void* record);

// 0x005D6430 -- nfs::stl::TakeShared_5d6430. thiscall, no stack words; it
// leaves the block at +0x00 of the holder and answers the holder.
using TakeSharedFn = void* NFS_THISCALL(void* holder);

// 0x005D78B0 -- nfs::stl::PushBackWide<nfs::stl::Wide_5d78b0>. thiscall, one
// stack word; the four bytes it copies carry a reference of their own.
using PushBackFn = void NFS_THISCALL(Vector* self, const void* value);

// 0x00652B00 -- five bytes of `jmp 0x007C7250`, which is the runtime's free.
// The original calls the relay and cleans one word after it, so cdecl is what
// the far end sees and cdecl is what is written here.
using FreeFn = void* (void* block);

constexpr unsigned kSlot = 0x10u;
constexpr unsigned kBlockRoom = 0xff8u;      // 0x1000 less the eight-byte head
constexpr auto kEmpty = NFS_DATA_LOCATION(sharedZeroSentinel);     // ""
constexpr auto kOverfullCount = NFS_DATA_LOCATION(bss_0091DFC4);

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// The name of the record, or the empty string when it has none.
const char* NameOf(const void* record) {
    const char* const name = At<const char*>(record, 0x0c);
    return name != nullptr ? name : Text(NFS_LOCATION_ADDRESS(kEmpty));
}

}  // namespace

// 0x005D84E0.
void* NFS_THISCALL InternRecord_5d84e0(void* self, const void* record) {
    const unsigned index = ::nfs::CodeAt<ProbeFn>(0x005cd2d0u)(self, record);
    const unsigned offset = index * kSlot;

    if (At<void*>(At<unsigned char*>(self, 0x00) + offset, 0x0c) != nullptr) {
        return At<unsigned char*>(self, 0x00) + offset;
    }

    // The length of the name and its terminator, counted the way the original
    // counts it.
    unsigned needed = 1u;
    for (const char* walk = NameOf(record); *walk != '\0'; ++walk) {
        ++needed;
    }

    Vector* const arena = At<Vector*>(self, 0x10);
    ::nfs::containers::PartitionSort::SortSharedBlocks(
        arena->first, arena->last,
        static_cast<int>(arena->last - arena->first) >> 2);

    unsigned char** cursor = reinterpret_cast<unsigned char**>(arena->first);
    if (cursor != reinterpret_cast<unsigned char**>(arena->last)) {
        for (;;) {
            if (kBlockRoom - At<unsigned>(*cursor, 0x04) >= needed) {
                break;
            }
            ++cursor;
            if (cursor == reinterpret_cast<unsigned char**>(arena->last)) {
                break;
            }
        }
    }

    if (cursor == reinterpret_cast<unsigned char**>(arena->last)) {
        void* holder = nullptr;
        ::nfs::Named<TakeSharedFn>(&::nfs::stl::TakeShared_5d6430)(&holder);
        ::nfs::CodeAt<PushBackFn>(0x005d78b0u)(arena, &holder);

        // The frame's own reference goes away. The vector took one of its own
        // in the push, so this does not free the block that was just added.
        --At<unsigned>(holder, 0x00);
        if (At<unsigned>(holder, 0x00) == 0u) {
            ::nfs::memory::runtime::Release(holder);
        }

        cursor = reinterpret_cast<unsigned char**>(arena->last) - 1;
    }

    unsigned char* const block = *cursor;
    const unsigned spent = At<unsigned>(block, 0x04);
    char* const place = reinterpret_cast<char*>(block + 8 + spent);
    At<unsigned>(block, 0x04) = spent + needed;

    {
        char* write = place;
        const char* read = NameOf(record);
        char one;
        do {
            one = *read++;
            *write++ = one;
        } while (one != '\0');
    }

    unsigned char* const slot = At<unsigned char*>(self, 0x00) + offset;
    At<unsigned>(slot, 0x04) = At<unsigned>(record, 0x04);
    At<unsigned>(slot, 0x08) = At<unsigned>(record, 0x08);
    At<unsigned>(slot, 0x00) = At<unsigned>(record, 0x00);
    At<void*>(slot, 0x0c) = place;

    const unsigned filled = At<unsigned>(self, 0x08) + 1u;
    At<unsigned>(self, 0x08) = filled;

    const unsigned mask = At<unsigned>(self, 0x04);
    const unsigned wanted = mask & At<unsigned>(record, 0x08);
    At<unsigned>(self, 0x0c) += (index - wanted) & mask;

    if (filled > (mask * 2u) / 3u) {
        ++*reinterpret_cast<unsigned*>(NFS_LOCATION_ADDRESS(kOverfullCount));
    }

    return At<unsigned char*>(self, 0x00) + offset;
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005d84e0, nfs::race::InternRecord_5d84e0);
NFS_DIAGNOSTIC_CODE(0x005d84e0, nfs::race::InternRecord_5d84e0);
