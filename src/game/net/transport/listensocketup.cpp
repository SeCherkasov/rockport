#include "game/net/transport/network_md5_state.h"
#include "game/string/formatting/formatter.h"
#include "game/net/transport/stream_cipher_state.h"
#include "game/net/sessions/datagram_session_control.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"



// OpenListenSocket, SetUpChannelKeys, EA library unit 26.

// Batch 15, fifteenth file.

namespace nfs::net {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// The module is built without a C library, so the string moves the original
// writes as `rep movs` are written as `rep movs` here too. Letting GCC see a
// loop instead would have it call memcpy, and there is none beside the game.
inline void CopyWords(void* to, const void* from, unsigned words) {
    void* d = to;
    const void* s = from;
    __asm__ volatile("rep movsl"
                     : "+D"(d), "+S"(s), "+c"(words)
                     :
                     : "memory");
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0085A7F0 -- derive the three keys a channel is encrypted with from one
// name, and start the cipher that carries it.
//
// cdecl, bare `ret`, four stack arguments; no caller of it is known, so what
// it leaves in eax is whatever 0x0085AEB0 answered, and that is what is
// answered here.
//
// Each key is the digest of the name wrapped in a word that says which
// direction it belongs to -- 'send-%s-send', 'recv-%s-recv', 'iv-%s-iv' --
// so the two directions never share a key even though they share a name. The
// digest is taken by the three calls 0x00856D90 / 0x00856DC0 / 0x00856E70 over
// a context of 0x5C bytes, and it is sixteen bytes wide.
//
// The channel keeps them at +0x00 (send), +0x10 (receive) and +0x20 (the
// starting vector), and holds a second copy of the first two at +0x30, which
// is what 0x0085AEB0 is handed afterwards -- the running state starts as the
// keys and is changed from there, so the pair at +0x00 has to survive it.
//
// The cipher's schedule is built by 0x0085AD50 from an eighty byte block that
// is the caller's secret, then the starting vector, then the caller's secret
// again. Both copies of the secret are thirty-two bytes and are moved with
// `rep movs`, as the original moves them.
int SetUpChannelKeys_85a7f0(void* channel, const void* secret, int tag,
                            const char* name) {
    unsigned char context[0x5c];
    unsigned char block[0x100];
    // The permutation and, past it, the two indices: 0x0085AD50 clears
    // +0x100 and +0x101 (0x0085AD67, 0x0085AD6E). A 0x100-byte schedule put
    // them on the saved registers.
    alignas(4) unsigned char schedule[0x104];

    using FormatFn = int(char*, const char*, ...);
    FormatFn* const Format = &::nfs::str::format::PrintfFormatter::PrintBuffer;

    char* const text = reinterpret_cast<char*>(block);

    Format(text, reinterpret_cast<const char*>(NFS_AT(rdata_008C7A90)), name);
    ::nfs::net::NetworkMd5State::Reset(context);
    ::nfs::net::NetworkMd5State::Append(context, text, -1);
    ::nfs::net::NetworkMd5State::Finish(context, channel, 0x10);

    Format(text, reinterpret_cast<const char*>(NFS_AT(rdata_008C7A80)), name);
    ::nfs::net::NetworkMd5State::Reset(context);
    ::nfs::net::NetworkMd5State::Append(context, text, -1);
    ::nfs::net::NetworkMd5State::Finish(context, static_cast<unsigned char*>(channel) + 0x10, 0x10);

    unsigned char* const kept = static_cast<unsigned char*>(channel) + 0x30;
    CopyWords(kept, channel, 8);
    At<int>(channel, 0x50) = tag;

    Format(text, reinterpret_cast<const char*>(NFS_AT(rdata_008C7A74)), name);
    ::nfs::net::NetworkMd5State::Reset(context);
    ::nfs::net::NetworkMd5State::Append(context, text, -1);
    ::nfs::net::NetworkMd5State::Finish(context, static_cast<unsigned char*>(channel) + 0x20, 0x10);

    CopyWords(block, secret, 8);
    CopyWords(block + 0x20, static_cast<unsigned char*>(channel) + 0x20, 4);
    CopyWords(block + 0x30, secret, 8);

    ::nfs::net::StreamCipherState::Schedule(schedule, block, 0x50, -1);

    return ::nfs::net::StreamCipherState::Transform(schedule, kept, 0x24);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0085a7f0, nfs::net::SetUpChannelKeys_85a7f0);
NFS_DIAGNOSTIC_CODE(0x0085a7f0, nfs::net::SetUpChannelKeys_85a7f0);
