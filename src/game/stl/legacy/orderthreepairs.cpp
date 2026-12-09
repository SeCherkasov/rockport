#include "core/hook.h"
#include "core/preserve.h"
#include "core/original.h"

namespace nfs::stl {

// 0x00455670. Three records of two words put in order of their first word,
// compared unsigned. Written as the original writes it: three conditional
// swaps in the order first-second, second-third, first-second. The middle
// pointer stays in eax from the first instruction to the last, so it is the
// answer -- `stl/median.cpp` reads it, and declaring this `void` would leave
// whatever our own code put there.
void* OrderThreePairs(void* first, void* second, void* third) {
    unsigned* const a = static_cast<unsigned*>(first);
    unsigned* const b = static_cast<unsigned*>(second);
    unsigned* const c = static_cast<unsigned*>(third);
    if (b[0] < a[0]) {
        const unsigned head = b[0];
        const unsigned tail = b[1];
        b[0] = a[0];
        b[1] = a[1];
        a[0] = head;
        a[1] = tail;
    }
    if (c[0] < b[0]) {
        const unsigned head = c[0];
        const unsigned tail = c[1];
        c[0] = b[0];
        c[1] = b[1];
        b[0] = head;
        b[1] = tail;
    }
    if (b[0] < a[0]) {
        const unsigned head = b[0];
        const unsigned tail = b[1];
        b[0] = a[0];
        b[1] = a[1];
        a[0] = head;
        a[1] = tail;
    }
    return second;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x00455670, nfs::stl::OrderThreePairs);
NFS_DIAGNOSTIC_CODE(0x00455670, nfs::stl::OrderThreePairs);
