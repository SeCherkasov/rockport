#include "game/net/transport/network_md5_state.h"
#include "core/hook.h"
#include "core/original.h"


// The sending side of net/packetverify.cpp (Check_85ab90): the last eight
// bytes of a packet take the digest of the ones before them.

namespace nfs::net {


// 0x0085AC90, 113 bytes. Without keys[0] the answer is 0 and nothing is
// written; a packet shorter than 8 bytes gets -1. Otherwise the digest of
// the first length - 8 bytes is finished straight into the last 8 bytes and
// the answer is 0. Only keys[0] is tested (the checker tests both words).
// The /GS cookie (0x00906980, check 0x007D6CB0) guards only the original's
// frame. Cdecl, `ret`.
int Sign_85ac90(void** keys, unsigned char* packet, int length) {
    if (keys[0] == nullptr) {
        return 0;
    }
    const int body = length - 8;
    if (body < 0) {
        return -1;
    }
    unsigned char state[0x5c];
    ::nfs::net::NetworkMd5State::Reset(state);
    ::nfs::net::NetworkMd5State::Append(state, packet, body);
    ::nfs::net::NetworkMd5State::Finish(state, packet + body, 8);
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0085AC90, nfs::net::Sign_85ac90);
NFS_DIAGNOSTIC_CODE(0x0085AC90, nfs::net::Sign_85ac90);
