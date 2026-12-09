#include "game/memory/byte_memory.h"
#include "game/stl/original_data/low_rdata.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// The map of a deque grows: a longer one is taken from the small-block pool and
// the old one is unrolled into it so that the ring starts at its beginning
// again.

namespace nfs::stl {
namespace {

template <class T>
inline T Read(const void* base, int offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

template <class T>
inline void Write(void* base, int offset, T value) {
    __builtin_memcpy(static_cast<unsigned char*>(base) + offset, &value,
                     sizeof value);
}

using ComplainFn = void NFS_THISCALL(void*);

// The three fills the original writes with `rep stosd`. A loop here would be
// turned back into a call to memset, and the original makes no call there.
inline void ClearWords(void* at, unsigned words) {
    void* cursor = at;
    unsigned left = words;
    __asm__ volatile("rep stosl"
                     : "+D"(cursor), "+c"(left)
                     : "a"(0)
                     : "memory");
}

}  // namespace

// 0x007103E0. thiscall with one stack argument and `ret 0x4`; its caller reads
// no answer, and overwrites eax with the object's own field on the next
// instruction.
//
// The deque keeps its map at +0x4, the map's length at +0x8 and how far into it
// the ring begins at +0xC, that last one in quarters of a slot. The argument
// says how many slots to add, but never fewer than half the map again and never
// fewer than eight -- unless growing by that much would pass the ceiling of
// 0x0FFFFFFF, in which case the argument stands as it is. Asking for more than
// the ceiling leaves at all is a length error, and 0x0070FAB0 throws it and
// never returns.
//
// The new map is filled in three or four pieces so that the ring, which wrapped
// in the old map, comes out unwrapped: what lay from the ring's start to the
// old map's end goes to the same place in the new one, what lay before it
// follows straight after, and the slots that are new are zeroed. Which piece is
// copied where depends on whether the ring began before or after the number of
// slots being added; either way the four pieces cover the new map exactly.
void NFS_THISCALL GrowMap_7103e0(void* self, unsigned count) {
    unsigned char* const deque = static_cast<unsigned char*>(self);
    const char* const tag = reinterpret_cast<const char*>(NFS_AT(stlPoolTag));

    const unsigned held = Read<unsigned>(deque, 8);
    if (0x0fffffffu - held < count) {
        ::nfs::CodeAt<ComplainFn>(0x0070fab0u)(self);
        __builtin_unreachable();
    }

    unsigned grow = held >> 1;
    if (grow < 8u) {
        grow = 8u;
    }
    if (count < grow && held <= 0x0fffffffu - grow) {
        count = grow;
    }

    const unsigned start = Read<unsigned>(deque, 0x0c) >> 2;

    unsigned char* const made = static_cast<unsigned char*>(
        ::nfs::memory::FastMemAlloc(::nfs::memory::kFastMem,
                                            (held + count) * 4u, tag));

    unsigned char* const map = Read<unsigned char*>(deque, 4);
    unsigned char* const middle = map + start * 4u;

    unsigned char* filled = static_cast<unsigned char*>(
        ::nfs::memory::Copy(made + start * 4u, middle,
                                           (held - start) * 4u));
    filled += (held - start) * 4u;

    if (start <= count) {
        unsigned char* end = static_cast<unsigned char*>(
            ::nfs::memory::Copy(filled, map, start * 4u));
        end += start * 4u;

        if (count - start != 0u) {
            ClearWords(end, count - start);
        }
        if (start != 0u) {
            ClearWords(made, start);
        }
    } else {
        ::nfs::memory::Copy(filled, map, count * 4u);

        unsigned char* end = static_cast<unsigned char*>(
            ::nfs::memory::Copy(made, map + count * 4u,
                                               (start - count) * 4u));
        end += (start - count) * 4u;

        if (count != 0u) {
            ClearWords(end, count);
        }
    }

    if (map != nullptr) {
        ::nfs::memory::FastMemFree(::nfs::memory::kFastMem,
                                           map, held * 4u, tag);
    }

    Write<unsigned char*>(deque, 4, made);
    Write<unsigned>(deque, 8, Read<unsigned>(deque, 8) + count);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x007103e0, nfs::stl::GrowMap_7103e0);
NFS_DIAGNOSTIC_CODE(0x007103e0, nfs::stl::GrowMap_7103e0);
