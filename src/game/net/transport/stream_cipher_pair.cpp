#include "game/net/transport/stream_cipher_pair.h"
#include "core/hook.h"

namespace nfs::net {

unsigned StreamCipherPair::InitializeHeld(StreamCipherPair* pair, const unsigned char* key) {
    pair->enabled = 0;
    if (key != nullptr) {
        pair->enabled = 1;
        pair->unk_04 = 0;
        StreamCipherState::Schedule(&pair->firstKeyHalf, key, 0x10, -1);
        StreamCipherState::Schedule(&pair->secondKeyHalf, key + 0x10, 0x10, -1);
    }
    return pair->enabled;
}

unsigned StreamCipherPair::Initialize(void*, const void*) {
    asm volatile("mov 4(%%esp),%%eax\n\tmov 8(%%esp),%%edx\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tlea 8(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret"
        :: [body] "i" (&InitializeHeld) : "eax", "ecx", "edx", "memory", "cc");
}

} // namespace nfs::net

NFS_BIND_CODE(0x0085a9d0, nfs::net::StreamCipherPair::Initialize);
NFS_DIAGNOSTIC_CODE(0x0085a9d0, nfs::net::StreamCipherPair::Initialize);
