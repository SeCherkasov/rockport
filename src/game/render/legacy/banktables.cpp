#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Removes matching entries from the paired render bank tables.

namespace nfs::render {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// `rep movs DWORD` written as the string operation the original uses. Spelled
// as a loop, or handed to __builtin_memmove, GCC at -O3 turns the run into a
// call the original does not make. Such a call would run -- msvcrt is a
// system library -- so what is lost is the shape, which `make calls` counts.
// The copy runs forward over overlapping
// words, which is what closing a hole by one slot needs.
inline void CopyDwordsForward(void* destination, const void* source,
                              unsigned count) {
    void* to = destination;
    const void* from = source;
    unsigned left = count;
    __asm__ volatile("rep movsl"
                     : "+D"(to), "+S"(from), "+c"(left)
                     :
                     : "memory");
}

}  // namespace

// 0x004FAF80. cdecl, one stack argument, bare `ret`.
//
// Find the entry and close the hole in both tables. The count is written back
// on every path that found something, including the one where the entry found
// was the last: there is nothing to move then, only one fewer entry.
void DropBankEntry_4faf80(unsigned value) {
    const unsigned count = NFS_OBJ(bss_00915FA8);
    if (count == 0) return;

    unsigned index = 0;
    for (;;) {
        if (Global<unsigned>(NFS_AT(bss_009159A0) + index * 4u) == value) break;
        ++index;
        if (index >= count) return;
    }

    const unsigned last = count - 1;
    if (index < last) {
        CopyDwordsForward(reinterpret_cast<void*>(NFS_AT(bss_00915A30) + index * 4u),
                          reinterpret_cast<void*>(NFS_AT(bss_00915A30, 0x4) + index * 4u),
                          last - index);
        CopyDwordsForward(reinterpret_cast<void*>(NFS_AT(bss_009159A0) + index * 4u),
                          reinterpret_cast<void*>(NFS_AT(bss_009159A0, 0x4) + index * 4u),
                          last - index);
    }
    NFS_OBJ(bss_00915FA8) = last;
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004faf80, nfs::render::DropBankEntry_4faf80);
NFS_DIAGNOSTIC_CODE(0x004faf80, nfs::render::DropBankEntry_4faf80);
