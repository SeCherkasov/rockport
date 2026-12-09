#include "game/net/transport/transport_record_reader.h"
#include "game/net/transport/network_md5_state.h"
#include "game/net/transport/stream_cipher_state.h"
#include "core/hook.h"
#include "core/original.h"


// The receiving side of net/packetappend.cpp: a record's header is skipped,
// its body unfolded and its digest checked.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00858AB0, 300 bytes. The record at +0x4018 of the block behind +0x120
// has a two-byte header when its first byte is above 0x7F, three bytes
// otherwise; its length is +0x4010 less the header. Without a digest key
// (+0x80A8 not positive) the answer is the record past the header. With a
// key the record is unfolded in place (0x0085AEB0 with the state +0x86BC),
// and a digest over the key +0x80AC, the body past the 16 digest bytes
// and the big-endian counter +0x8018 (0x00856D90/0x00856DC0/0x00856E70,
// state 0x5C bytes like the sender's) must match those 16 bytes: then
// +0x4010 and +0x400C take the body length and the body is the answer,
// otherwise null. The counter +0x8018 goes up either way. The stack cookie
// is not reproduced. Cdecl, `ret`.

unsigned char* TransportRecordReader::Verify(void* self) {
    unsigned char* const block = At<unsigned char*>(self, 0x120);
    const unsigned header = block[0x4018] > 0x7f ? 2u : 3u;
    unsigned char* record = block + 0x4018 + header;
    int length = At<int>(block, 0x4010) - static_cast<int>(header);
    if (At<int>(block, 0x80a8) > 0) {
        ::nfs::net::StreamCipherState::Transform(block + 0x86bc, record, length);
        unsigned char counter[4];
        counter[0] = block[0x801b];
        counter[1] = block[0x801a];
        counter[2] = static_cast<unsigned char>(At<unsigned>(block, 0x8018) >>
                                                8);
        counter[3] = block[0x8018];
        unsigned char state[0x5c];
        ::nfs::net::NetworkMd5State::Reset(state);
        ::nfs::net::NetworkMd5State::Append(state, block + 0x80ac,
                                               At<int>(block, 0x80a8));
        length -= 0x10;
        unsigned char* const body = record + 0x10;
        ::nfs::net::NetworkMd5State::Append(state, body, length);
        ::nfs::net::NetworkMd5State::Append(state, counter, 4);
        unsigned digest[4];
        ::nfs::net::NetworkMd5State::Finish(state, digest, 0x10);
        const unsigned* const sent = reinterpret_cast<unsigned*>(record);
        if (digest[0] == sent[0] && digest[1] == sent[1] &&
            digest[2] == sent[2] && digest[3] == sent[3]) {
            record = body;
            At<int>(block, 0x4010) = length;
            At<int>(block, 0x400c) = length;
        } else {
            record = nullptr;
        }
    }
    ++At<int>(block, 0x8018);
    return record;
}

// 0x0085AB90, 173 bytes. Checks the trailer of a packet: without both words
// of `keys` set the answer is 0, and a packet shorter than 8 bytes gets -1.
// Otherwise the digest of the first length - 8 bytes (0x00856D90 on a
// frame state of 0x5C bytes, as the original's frame holds; 0x00856DC0;
// 0x00856E70 into 0x10 bytes) is compared word by word (`repz cmpsd`, 2)
// with the last 8 bytes: 0 when they match, -2 when not. The /GS cookie
// (0x00906980, check 0x007D6CB0) guards only the original's frame. Cdecl,
// `ret`.
int TransportRecordReader::CheckTrailer(void** keys, const unsigned char* packet, int length) {
    if (keys[0] == nullptr || keys[1] == nullptr) {
        return 0;
    }
    if (length < 8) {
        return -1;
    }
    unsigned digest[4];
    unsigned char state[0x5c];
    ::nfs::net::NetworkMd5State::Reset(state);
    ::nfs::net::NetworkMd5State::Append(state, packet, length - 8);
    ::nfs::net::NetworkMd5State::Finish(state, digest, 0x10);
    const unsigned* const tail =
        reinterpret_cast<const unsigned*>(packet + length - 8);
    const bool same = tail[0] == digest[0] && tail[1] == digest[1];
    return (static_cast<int>(same) - 1) & ~1;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00858AB0, nfs::net::TransportRecordReader::Verify);
NFS_DIAGNOSTIC_CODE(0x00858AB0, nfs::net::TransportRecordReader::Verify);
NFS_BIND_CODE(0x0085AB90, nfs::net::TransportRecordReader::CheckTrailer);
NFS_DIAGNOSTIC_CODE(0x0085AB90, nfs::net::TransportRecordReader::CheckTrailer);
