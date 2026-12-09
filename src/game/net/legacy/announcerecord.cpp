#include "game/net/transport/protocol_ascii.h"
#include "game/time/clock.h"
#include "game/net/transport/socketrecordprefix.h"
#include "game/memory/allocation/network_heap.h"
#include "game/net/transport/session_lock.h"
#include "core/hook.h"
#include "core/original.h"

// 0x0084CAF0. Announce a service on the LAN and remember what was announced.
//
// The object at the first argument keeps a singly linked list of 0x1A4-byte
// records at +0x24, chained through +0x1A0; the same record layout the array
// walked by 0x0084D0F0 uses -- name at +0x8, kind at +0x28 -- with two more
// strings behind it, the long one at +0x48 and the short one at +0x108. The
// four length limits are the sizes of those four fields less their terminator:
// 0x1F, 0x1F, 0xBF and 0x77, and each has its own refusal, -1 through -4.
//
// A record already carrying this name and kind is not announced again: only
// the two trailing strings are brought up to date, and each that actually
// changed pushes the record's deadline at +0x180 one tick into the past, which
// is what makes the sweep send it again. The comparison is 0x0084C580, the
// case-insensitive one, taking both arguments in registers.
//
// A record that is not there yet is built, sent once and put at the head of
// the list. Three things about the way it is built are the original's and not
// an accident:
//
//   * the block comes from 0x0078AF30 and is never cleared, and 0x180 bytes of
//     it go out on the wire -- everything the four strings do not reach is
//     whatever the allocator last left there;
//   * the header is 'g', 'E', 'A', then the clamped interval, then the tick
//     spread over four bytes at +0x4..+0x7 with its own low byte read back out
//     of +0x180 rather than out of the register;
//   * +0x180 holds the tick while the header is being written and the deadline
//     -- the tick plus 0xFA -- only after the send.
//
// The interval is clamped before anything else: zero means 0x1E, anything
// under 2 becomes 2 and anything over 0xFA becomes 0xFA. MSVC writes the
// clamped value back into the caller's own argument slot and reads it from
// there; the value is the same either way.
//
// cdecl, bare `ret`, six stack arguments.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

constexpr unsigned kRecordSize = 0x1a4;
constexpr unsigned kName = 0x8;
constexpr unsigned kKind = 0x28;
constexpr unsigned kLong = 0x48;
constexpr unsigned kShort = 0x108;
constexpr unsigned kDeadline = 0x180;
constexpr unsigned kNext = 0x1a0;

// The byte-at-a-time copy the original writes at each of its four string
// copies and at the two refreshes: `mov cl,[eax]; mov [edx+eax],cl; inc eax`
// until the byte is zero, terminator included. Written as a loop over bytes
// rather than as a call: the original makes no call there.
void CopyText(char* destination, const char* source) {
    for (;;) {
        const char c = *source;
        *destination = c;
        ++source;
        ++destination;
        if (c == '\0') {
            return;
        }
    }
}

unsigned TextLength(const char* text) {
    const char* p = text;
    while (*p != '\0') {
        ++p;
    }
    return static_cast<unsigned>(p - text);
}

}  // namespace

int Announce_84caf0(void* self, const char* name, const char* kind,
                    const char* payload, const char* tail, int interval) {
    int period = interval;
    if (period == 0) {
        period = 0x1e;
    } else if (period < 2) {
        period = 2;
    } else if (period > 0xfa) {
        period = 0xfa;
    }

    if (name == nullptr || *name == '\0' || TextLength(name) > 0x1f) {
        return -1;
    }
    if (kind == nullptr || *kind == '\0' || TextLength(kind) > 0x1f) {
        return -2;
    }
    if (payload == nullptr || TextLength(payload) > 0xbf) {
        return -3;
    }
    if (tail == nullptr || TextLength(tail) > 0x77) {
        return -4;
    }

    for (void* record = At<void*>(self, 0x24); record != nullptr;
         record = At<void*>(record, kNext)) {
        if (::nfs::net::ProtocolAscii::CompareNoCase(
                name, &At<const char>(record, kName)) != 0) {
            continue;
        }
        if (::nfs::net::ProtocolAscii::CompareNoCase(
                kind, &At<const char>(record, kKind)) != 0) {
            continue;
        }

        // The record is already announced. Only what changed is written, and
        // each change moves the deadline one tick behind the present so the
        // sweep picks the record up again.
        char* const held_tail = &At<char>(record, kShort);
        if (::nfs::net::ProtocolAscii::CompareNoCase(tail, held_tail) != 0) {
            CopyText(held_tail, tail);
            At<unsigned>(record, kDeadline) =
                ::nfs::time::TickCount() - 1;
        }
        char* const held_payload = &At<char>(record, kLong);
        if (::nfs::net::ProtocolAscii::CompareNoCase(payload, held_payload) != 0) {
            CopyText(held_payload, payload);
            At<unsigned>(record, kDeadline) =
                ::nfs::time::TickCount() - 1;
        }
        return 0;
    }

    void* const record = ::nfs::memory::AllocateNetworkBlock(kRecordSize);
    const unsigned tick = ::nfs::time::TickCount();

    At<unsigned>(record, kDeadline) = tick;
    At<unsigned char>(record, 0x0) = 'g';
    At<unsigned char>(record, 0x1) = 'E';
    At<unsigned char>(record, 0x2) = 'A';
    At<unsigned char>(record, 0x3) = static_cast<unsigned char>(period);
    At<unsigned char>(record, 0x4) = static_cast<unsigned char>(tick >> 24);
    At<unsigned char>(record, 0x5) = static_cast<unsigned char>(tick >> 16);
    At<unsigned char>(record, 0x6) = static_cast<unsigned char>(tick >> 8);
    At<unsigned char>(record, 0x7) = At<unsigned char>(record, kDeadline);

    CopyText(&At<char>(record, kName), name);
    CopyText(&At<char>(record, kKind), kind);
    CopyText(&At<char>(record, kShort), tail);
    CopyText(&At<char>(record, kLong), payload);

    SocketRecordPrefix::SendPacket(
        reinterpret_cast<SocketRecordPrefix*>(At<unsigned>(self, 0x38)), record, 0x180, 0,
                                 &At<const unsigned char>(self, 0x3c), 0x10);

    At<unsigned>(record, kDeadline) = ::nfs::time::TickCount() + 0xfa;

    ::nfs::net::SessionLock::Acquire(self);
    At<void*>(record, kNext) = At<void*>(self, 0x24);
    At<void*>(self, 0x24) = record;
    ::nfs::net::SessionLock::Release(self);
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0084caf0, nfs::net::Announce_84caf0);
NFS_DIAGNOSTIC_CODE(0x0084caf0, nfs::net::Announce_84caf0);
