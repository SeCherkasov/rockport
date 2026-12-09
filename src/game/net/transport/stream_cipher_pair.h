#pragma once

#include "game/net/transport/stream_cipher_state.h"

namespace nfs::net {

struct __attribute__((packed, may_alias)) StreamCipherPair {
    volatile unsigned enabled;
    volatile unsigned unk_04;
    StreamCipherState secondKeyHalf;
    StreamCipherState firstKeyHalf;

    // Both pointers are captured before the enabled word is cleared. A null
    // key only disables the pair; the other fields retain their contents.
    __attribute__((naked))
    static unsigned Initialize(void* pair, const void* key);
private:
    __attribute__((noipa, force_align_arg_pointer))
    static unsigned InitializeHeld(StreamCipherPair* pair, const unsigned char* key);
};
static_assert(offsetof(StreamCipherPair, secondKeyHalf) == 8);
static_assert(offsetof(StreamCipherPair, firstKeyHalf) == 0x10a);
static_assert(sizeof(StreamCipherPair) == 0x20c);

} // namespace nfs::net
