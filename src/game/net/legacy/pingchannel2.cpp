#include "game/net/transport/socketrecordprefix.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/memory/allocation/network_heap.h"
#include "game/net/transport/session_lock.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void* NFS_REGPARM3 MakeQueuedPacket_855e40(int length, const void* datagram, const void* header);
}  // namespace nfs::net



// The receive side of the ping channel opened by 0x00856250 (belongs next
// to net/pingchannel.cpp): the socket callback it arms with 0x00855F10.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline unsigned BigEndian32_855f10(const unsigned char* at) {
    unsigned value = at[0];
    value = (value << 8) | at[1];
    value = (value << 8) | at[2];
    value = (value << 8) | at[3];
    return value;
}

}  // namespace

// 0x0084B1E0 -- SocketRecordPrefix::ReceiveDatagram: recvfrom, cdecl, six words.
// 0x00855E40 -- ours, MakeQueuedPacket_855e40: the length in eax, the
// datagram in edx, the sender in ecx, nothing on the stack (regparm three,
// `ret` bare); the record or null in eax.
using MakeRecord855f10Fn = void* NFS_REGPARM3(int length,
                                              const void* datagram,
                                              const void* sender);
// 0x0078AF30 -- the packet allocator, cdecl, one word.
// 0x0084BD60 / 0x0084BDF0 -- enter and leave a lock record, cdecl, one word.
using Lock855f10Fn = void(void* lock);
// 0x007D6CB0 -- the frame cookie check, the cookie in ecx.

// 0x00855F10, 347 bytes. The socket callback of the ping channel: cdecl,
// three words (socket, event, channel), bare `ret`, the answer 0 (`xor
// eax,eax` before the cookie check). Only the channel is read.
//
// 0x00855F2B..0x00855F5B: receive into a 0x424-byte buffer with a 0x10-byte
//   sender (length word 0x10) from the channel's socket (+0x0); a count of
//   zero or less ends it.
// 0x00855F63..0x0085601B: while the free count at +0x34 is 1 or more
//   (signed), the kind byte at +0x14 picks the record: 0 -- 0x00855E40 with
//   the count, the buffer and the sender; 0x0B -- a record of count + 0x18
//   bytes filled here (+0x8 the big-endian word at +0xC, +0x4 the
//   big-endian half at +0x1A, +0x15 the byte at +0x18, +0x14 = 0x0B, the
//   rest zero, in the original's order). Anything else, or no room, drops
//   the datagram. A record is appended at the tail of the list at +0x30
//   under the lock at +0xC, and the free count goes down by one.
// 0x0085601E..0x0085604C: the next receive; a positive count loops.
int Receive_855f10(void* /* socket */, int /* event */, void* channel) {
    const unsigned cookie = runtime::StackCookie::Capture();
    unsigned char sender[0x10];
    unsigned char buffer[0x424];
    int senderLength = 0x10;
    int count = SocketRecordPrefix::ReceiveDatagram(
        reinterpret_cast<SocketRecordPrefix*>(At<void*>(channel, 0x0)), buffer, 0x424, 0, sender, &senderLength);
    while (count > 0) {
        if (At<int>(channel, 0x34) >= 1) {
            const unsigned char kind = buffer[0x14];
            void* record = nullptr;
            bool known = true;
            if (kind == 0) {
                record = ::nfs::Named<MakeRecord855f10Fn>(&::nfs::net::MakeQueuedPacket_855e40)(
                    count, buffer, sender);
            } else if (kind == 0xb) {
                record = ::nfs::memory::AllocateNetworkBlock(
                    static_cast<unsigned>(count) + 0x18u);
                if (record != nullptr) {
                    At<unsigned>(record, 0x0) = 0;
                    At<unsigned>(record, 0x8) =
                        BigEndian32_855f10(buffer + 0xc);
                    At<unsigned>(record, 0xc) = 0;
                    At<unsigned>(record, 0x4) =
                        (static_cast<unsigned>(buffer[0x1a]) << 8) |
                        buffer[0x1b];
                    At<unsigned>(record, 0x10) = 0;
                    At<unsigned char>(record, 0x15) = buffer[0x18];
                    At<unsigned char>(record, 0x14) = 0xb;
                }
            } else {
                known = false;
            }
            if (known && record != nullptr) {
                unsigned char* const at = static_cast<unsigned char*>(channel);
                ::nfs::net::SessionLock::Acquire(at + 0xc);
                void** tail = &At<void*>(channel, 0x30);
                while (*tail != nullptr) {
                    tail = static_cast<void**>(*tail);
                }
                *tail = record;
                At<int>(channel, 0x34) -= 1;
                ::nfs::net::SessionLock::Release(at + 0xc);
            }
        }
        senderLength = 0x10;
        count = SocketRecordPrefix::ReceiveDatagram(
            reinterpret_cast<SocketRecordPrefix*>(At<void*>(channel, 0x0)), buffer, 0x424, 0, sender,
            &senderLength);
    }
    runtime::StackCookie::Check(cookie);
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00855f10, nfs::net::Receive_855f10);
NFS_DIAGNOSTIC_CODE(0x00855f10, nfs::net::Receive_855f10);
