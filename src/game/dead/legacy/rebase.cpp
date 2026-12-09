#include "game/memory/runtime_memory.h"
#include "core/hook.h"

namespace nfs::dead {

// 0x5D1D60, 209 bytes. std::rotate over an array of counted handles (the
// count is the first word of the object pointed at): the cycle-leader
// form, cycles taken from gcd(length, shift) down to 1. The handle lifted
// out of each cycle is counted up while it is held and counted down after
// it is put back, freeing the object (0x652B00) if that reached zero; the
// moves inside the cycle are plain copies. cdecl, plain ret.
void RotateHandles_5d1d60(void* firstRaw, void* middleRaw, void* lastRaw) {
    unsigned** const first = static_cast<unsigned**>(firstRaw);
    unsigned** const middle = static_cast<unsigned**>(middleRaw);
    unsigned** const last = static_cast<unsigned**>(lastRaw);
    const int shift = static_cast<int>(middle - first);
    const int length = static_cast<int>(last - first);
    int gcd = length;
    for (int rest = shift; rest != 0;) {
        const int next = gcd % rest;
        gcd = rest;
        rest = next;
    }
    if (gcd >= length || gcd <= 0) {
        return;
    }
    for (int cycle = gcd; cycle > 0; --cycle) {
        unsigned** const start = first + cycle;
        unsigned* const held = *start;
        ++*held;
        unsigned** hole = start;
        unsigned** source = hole + shift == last ? first : hole + shift;
        while (source != start) {
            *hole = *source;
            hole = source;
            source = shift < last - source
                         ? source + shift
                         : first + (shift - (last - source));
        }
        *hole = held;
        if (--*held == 0) {
            ::nfs::memory::runtime::Release(held);
        }
    }
}

}  // namespace nfs::dead

NFS_BIND_CODE(0x005d1d60, nfs::dead::RotateHandles_5d1d60);
NFS_DIAGNOSTIC_CODE(0x005d1d60, nfs::dead::RotateHandles_5d1d60);
