#include "core/hook.h"
#include "core/preserve.h"

// Folding a status word handed in a register into an answer code. Placed by
// its neighbours: 0x00844120 (net/lib24helpers.cpp) and 0x00844410
// (net/pingsweep.cpp).

namespace nfs::net {
namespace {

// 0x00844320, 22 bytes. With bit 0x2000 of the word set (`test ah,0x20`)
// the answer is -2; otherwise the word with bits 12..15 cleared
// (`and eax,0xffff0fff`), and -1 when nothing is left. The word arrives in
// eax outside any convention; nothing on the stack, cdecl, bare `ret`, the
// answer in eax. No call site or reference remains in the image.
int FoldBody_844320(unsigned status) {
    if ((status & 0x2000u) != 0) {
        return -2;
    }
    const unsigned rest = status & 0xffff0fffu;
    if (rest == 0) {
        return -1;
    }
    return static_cast<int>(rest);
}

}  // namespace

NFS_TAKE_EAX_CDECL_R(0, int, Fold_844320,
                     ([[maybe_unused]] unsigned status), FoldBody_844320)

}  // namespace nfs::net

NFS_BIND_CODE(0x00844320, nfs::net::Fold_844320);
NFS_DIAGNOSTIC_CODE(0x00844320, nfs::net::Fold_844320);
