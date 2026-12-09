#include "game/net/transport/stream_cipher_state.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"


// Keying a cipher stream from a ticket. Nothing calls the body and no table
// holds it; it is placed in net because the object it fills is the cipher
// stream of net/streamcipher.cpp (which this file belongs next to): +0x0
// the enabled word, +0x4 the flag, +0x8 the receiving state and +0x10A the
// sending state, both keyed by 0x0085AD50, whose other callers are all in
// net/ (handshakepump.cpp, listensocketup.cpp, lib27helpers.cpp).

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}


}  // namespace

// 0x0085AA20, 318 bytes. A null ticket clears the stream's +0x0 and
// answers 0. Otherwise:
//
// 0x0085AA5D..0x0085AAB0: the 0x34-byte ticket is copied (13 words,
//   `rep movsd`) and an 0x50-byte key is built from the 32-byte secret,
//   the ticket's first four words and the secret again (8 words, 4 words,
//   8 words).
// 0x0085AAB2..0x0085AAD4: a scratch state is keyed with it (one round,
//   passed as -1) and decrypts the ticket's last 0x24 bytes in place.
// 0x0085AAD8..0x0085AAEE: the ticket's word +0x30 is its issue time;
//   later than `now`, or more than 0xE10 (3600) before it, answers -1
//   and leaves the stream alone (both compares unsigned, `ja`).
// 0x0085AAF0..0x0085AB2E: the receiving state (+0x8) is keyed with the
//   16 bytes at ticket +0x10, the sending state (+0x10A) with the 16 at
//   +0x20, one round each; +0x0 becomes 1, +0x4 becomes 0; answers 1.
//
// The security cookie is not reproduced (see net/paramtext.cpp). Cdecl,
// four words, bare `ret`.
int KeyFromTicket_85aa20(void* stream, const void* ticket, const void* secret,
                         unsigned now) {
    if (ticket == nullptr) {
        At<int>(stream, 0x0) = 0;
        return 0;
    }

    unsigned copy[13];
    ::nfs::CopyWords(copy, ticket, 13u);

    unsigned key[20];
    ::nfs::CopyWords(key, secret, 8u);
    key[8] = copy[0];
    key[9] = copy[1];
    key[10] = copy[2];
    key[11] = copy[3];
    ::nfs::CopyWords(key + 12, secret, 8u);

    unsigned char state[0x102];
    ::nfs::net::StreamCipherState::Schedule(state, key, 0x50, -1);
    ::nfs::net::StreamCipherState::Transform(
        state, reinterpret_cast<unsigned char*>(copy) + 0x10, 0x24);

    const unsigned issued = copy[12];
    if (issued > now || now - issued > 0xe10u) {
        return -1;
    }

    unsigned char* const at = static_cast<unsigned char*>(stream);
    ::nfs::net::StreamCipherState::Schedule(
        at + 0x8, reinterpret_cast<unsigned char*>(copy) + 0x10, 0x10, -1);
    ::nfs::net::StreamCipherState::Schedule(
        at + 0x10a, reinterpret_cast<unsigned char*>(copy) + 0x20, 0x10, -1);
    At<int>(stream, 0x0) = 1;
    At<int>(stream, 0x4) = 0;
    return 1;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0085aa20, nfs::net::KeyFromTicket_85aa20);
NFS_DIAGNOSTIC_CODE(0x0085aa20, nfs::net::KeyFromTicket_85aa20);
