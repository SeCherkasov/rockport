#include "game/net/transport/transport_record_writer.h"
#include "game/net/transport/network_md5_state.h"
#include "game/net/transport/stream_cipher_state.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"


// 0x008588B0, 506 bytes. cdecl -- bare `ret` at 0x00858A98 and 0x00858AA9 --
// with three stack words: the owner, the payload and its length. The two
// callers are 0x00859E60 and 0x0085A550.
//
// The owner keeps the packet under construction at +0x120, and that block is
// what the whole body writes:
//
//   +0x0000  the offset the finished header starts at
//   +0x0004  how many bytes stand behind that offset
//   +0x0008  the header and the payload, in that order
//   +0x000C  sixteen bytes of digest, when the block is signed
//   +0x4008  a counter, raised once per appended payload
//   +0x8130  the key the digest is taken over
//   +0x812C  how long that key is; zero means the block is not signed
//   +0x81B0  what the payload length is rounded up to
//   +0x87BE  the state the digest is folded through
//
// A length below 1 or above 0x3E80 is refused with -1 and nothing is written.
//
// The payload goes in eight bytes past the block, behind a header of four
// bytes -- twenty when the block is signed, which is where the digest fits --
// and is then padded with zeroes up to the rounding at +0x81B0.
//
// A signed block then takes its digest over the key, over the payload as
// written, and over the counter at +0x4008 spelled high byte first, and folds
// the result through 0x0085AEB0.
//
// Last the length goes in, two bytes, high byte first, ending one byte below
// the payload: at +0x0A and +0x0B with no padding, at +0x09 and +0x0A with
// padding, in which case +0x0B carries how many pad bytes there are. With no
// padding the high byte also carries 0x80. The offset the pair begins at is
// what lands in the block's own +0x00.
//
// The original spends the caller's own first and third argument slots as
// scratch for those two numbers; it owns them, and nothing here reads the
// arguments after that point.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x0085AEB0, cdecl: the state at +0x87BE, the digest, and how much stands
// behind the header.
using FoldFn = void(void* state, void* digest, int count);

}  // namespace

int TransportRecordWriter::Append(void* self, const void* payload, int length) {
    unsigned char* const block = At<unsigned char*>(self, 0x120);
    if (length < 1 || length > 0x3e80) {
        return -1;
    }

    // Where the length pair ends, counted back from the payload. It is four
    // while there is no padding and three once there is; the original keeps it
    // in the caller's first argument slot.
    int tail = 4;

    const int keyLength = At<int>(block, 0x812c);
    const int header = keyLength > 0 ? 0x14 : 0x4;

    ::nfs::CopyBlock(block + header + 8, payload,
                     static_cast<unsigned>(length));
    int used = header + length;

    // The padding, and with it the caller's third argument slot.
    int padding = 0;
    const int rounding = At<int>(block, 0x81b0);
    if (rounding > 0) {
        padding = (rounding - length % rounding) % rounding;
    }
    ::nfs::FillBlock(block + used + 8, 0u, static_cast<unsigned>(padding));
    used += padding;

    if (At<int>(block, 0x812c) > 0) {
        // The counter, high byte first.
        unsigned char counter[4];
        counter[0] = block[0x400b];
        counter[1] = block[0x400a];
        counter[2] = block[0x4009];
        counter[3] = block[0x4008];

        // The frame gives the state 0x5C bytes, between its own base and the
        // stack cookie; that is what the original reserves for it.
        unsigned char state[0x5c];
        ::nfs::net::NetworkMd5State::Reset(state);
        ::nfs::net::NetworkMd5State::Append(state, block + 0x8130,
                                          At<int>(block, 0x812c));
        ::nfs::net::NetworkMd5State::Append(state, block + header + 8,
                                          used - header);
        ::nfs::net::NetworkMd5State::Append(state, counter, 4);
        ::nfs::net::NetworkMd5State::Finish(state, block + 0xc, 0x10);
    }

    if (At<int>(block, 0x812c) > 0) {
        ::nfs::net::StreamCipherState::Transform(block + 0x87be, block + 0xc, used - 4);
    }

    if (padding > 0) {
        tail = 3;
        block[0xb] = static_cast<unsigned char>(padding);
    }

    int value = used - 4;
    --tail;
    block[8 + tail] = static_cast<unsigned char>(value);
    --tail;
    value >>= 8;
    block[8 + tail] = static_cast<unsigned char>(value);
    if (padding == 0) {
        block[8 + tail] = static_cast<unsigned char>(value | 0x80);
    }

    const int count = At<int>(block, 0x4008);
    At<int>(block, 0x4) = used;
    At<int>(block, 0x4008) = count + 1;
    At<int>(block, 0x0) = tail;
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008588b0, nfs::net::TransportRecordWriter::Append);
NFS_DIAGNOSTIC_CODE(0x008588b0, nfs::net::TransportRecordWriter::Append);
