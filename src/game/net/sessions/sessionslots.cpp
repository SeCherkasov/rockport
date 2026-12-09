#include "core/hook.h"
#include "core/original.h"

// Slot queries over a session record, called from net/session.cpp: the
// selector at +0x58 picks one of the words from +0x18, the state at +0x5C,
// the slot array whose base is at +0x04 (16-byte entries) and the block at
// +0x7C.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00835B20, 27 bytes. The state word at +0x5C when the entry the
// selector at +0x58 picks (word at +0x18 + 4 * selector) equals `value`,
// else 3. Called from 0x0078B3A0, 0x0078B420 and 0x00792AF0. cdecl, two
// words, `ret`.
unsigned StateIf_835b20(void* record, unsigned value) {
    const unsigned selector = At<unsigned>(record, 0x58);
    if (At<unsigned>(record, 0x18 + selector * 4u) != value) {
        return 3u;
    }
    return At<unsigned>(record, 0x5c);
}

// 0x00835B50, 18 bytes. The address of +0x7C when `which` is 0, else null.
// Called from 0x0078B3F0 and 0x0078B5E0. cdecl, two words, `ret`.
void* Block_835b50(void* record, unsigned which) {
    if (which != 0u) {
        return nullptr;
    }
    return static_cast<unsigned char*>(record) + 0x7c;
}

// 0x00835BB0, 26 bytes. The index of the 16-byte entry `slot` in the array
// whose base is at +0x04 (difference shifted right by 4, signed `sar`), or
// 9 when the entry's first word is -1. Called from 0x0078B490. cdecl, two
// words, `ret`.
unsigned Index_835bb0(void* record, unsigned char* slot) {
    if (At<int>(slot, 0) == -1) {
        return 9u;
    }
    const int distance = static_cast<int>(
        reinterpret_cast<unsigned>(slot) - At<unsigned>(record, 0x04));
    return static_cast<unsigned>(distance >> 4);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00835b20, nfs::net::StateIf_835b20);
NFS_DIAGNOSTIC_CODE(0x00835b20, nfs::net::StateIf_835b20);
NFS_BIND_CODE(0x00835b50, nfs::net::Block_835b50);
NFS_DIAGNOSTIC_CODE(0x00835b50, nfs::net::Block_835b50);
NFS_BIND_CODE(0x00835bb0, nfs::net::Index_835bb0);
NFS_DIAGNOSTIC_CODE(0x00835bb0, nfs::net::Index_835bb0);
