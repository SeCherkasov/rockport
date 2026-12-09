#include "game/net/transport/network_md5_state.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/parameters/hex_range_reader.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// An MD5 digest over a text and the memory ranges the text lists, next to
// net/digest.cpp (the one-shot digests over a single range) and
// net/hexrange.cpp (0x00845E90, the hex reader it calls).

namespace nfs::net {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


}  // namespace

// 0x00845F00, 263 bytes. MD5 of `length` bytes of `text` (a negative
// length has the feeder measure the text), then of every range the text
// lists as `start:end` pairs in hex separated by ',' -- each start read
// inline (0x00845F40..0x00845F6F, signed compares, a letter of either case
// adds 9 before its low four bits are taken), each end by 0x00845E90 --
// and then of the text once more, finished into `room` bytes at `into`.
// A range is fed only when start and end are both non-zero, start is at
// or above the word at 0x0090D358, end below the word at 0x0090D35C and
// start below end (unsigned). A start not followed by ':' ends the list;
// the end compared then is the one before it, or at first the text
// pointer itself (ebx, 0x00845F3A). A null text skips the list. /GS
// frame: cookie 0x00906980, check 0x007D6CB0; the MD5 state is the 0x5C
// bytes below the cookie. cdecl, four words, bare `ret`; the one caller
// 0x00835E00 reads no answer.
void DigestRanges_845f00(const char* text, int length, void* into,
                         int room) {
    const unsigned cookie = runtime::StackCookie::Capture();
    unsigned char state[0x5c];
    ::nfs::net::NetworkMd5State::Reset(state);
    ::nfs::net::NetworkMd5State::Append(state, text, length);
    if (text != nullptr) {
        unsigned end = reinterpret_cast<unsigned>(text);
        const signed char* cursor =
            reinterpret_cast<const signed char*>(text);
        do {
            unsigned start = 0;
            const signed char* scan = cursor;
            for (;; ++scan) {
                signed char c = *scan;
                if (c >= '0' && c <= '9') {
                } else if ((c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')) {
                    c = static_cast<signed char>(c + 9);
                } else {
                    break;
                }
                start = (start << 4) | (static_cast<unsigned char>(c) & 0xfu);
            }
            if (*scan != ':') {
                cursor = nullptr;
            } else {
                unsigned read;
                const signed char* after = HexRangeReader::ReadNumber(scan + 1, &read);
                if (*after == ',') {
                    ++after;
                }
                end = read;
                cursor = after;
            }
            if (start != 0 && end != 0 &&
                start >= NFS_OBJ(data_0090D358) &&
                end < NFS_OBJ(data_0090D35C) && start < end) {
                ::nfs::net::NetworkMd5State::Append(
                    state, reinterpret_cast<const void*>(start),
                    static_cast<int>(end - start));
            }
        } while (cursor != nullptr);
    }
    ::nfs::net::NetworkMd5State::Append(state, text, length);
    ::nfs::net::NetworkMd5State::Finish(state, into, room);
    runtime::StackCookie::Check(cookie);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00845f00, nfs::net::DigestRanges_845f00);
NFS_DIAGNOSTIC_CODE(0x00845f00, nfs::net::DigestRanges_845f00);
