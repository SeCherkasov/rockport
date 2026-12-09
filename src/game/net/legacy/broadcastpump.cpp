#include "game/net/transport/protocol_ascii.h"
#include "game/time/clock.h"
#include "game/memory/allocation/heap.h"
#include "game/net/transport/ipv4_socket_address.h"
#include "game/net/transport/socketrecordprefix.h"
#include "game/net/transport/session_lock.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net
namespace nfs::time {
unsigned TickCount();
}  // namespace nfs::time



// The two halves of the LAN broadcast service whose constructor stands in
// broadcastservice.cpp: the announce at 0x0084C5C0 and the pump at
// 0x0084C630 that the socket record calls back with (conn, 0, service).
//
// Both carry the /GS cookie -- ds:0x00906980 into the last frame word and
// back into ecx for 0x007D6CB0 at every exit. That is the compiler's guard,
// not behaviour, and it is left out here for the same reason an MSVC
// exception frame is.
//
// 0x0084C5C0 takes the service in edx and nothing on the stack: `lea eax,
// [edx+0x3c]` at 0x0084C5E8 reads it before anything writes it. That is
// regparm with the first slot spent, so the body below is declared
// NFS_REGPARM3 over an unread eax, the way musictracks.cpp declares
// 0x0044B5C0. The packet it sends is 0x180 zeroed bytes with 'g', 'E', 'A'
// in the first three and '?' in the ninth -- the bare "who is there".
//
// 0x0084C630 is cdecl over three stack words and reads only the third, the
// service, out of [esp+0x1BC] behind its own two pushes. It answers nought
// through `xor eax,eax` at 0x0084CA17; the call site in
// sessionserialport.cpp already carried the shape and ignores it.
//
// What it does, in the order the original does it:
//
//   * the whole of it happens inside the service's own lock, and a lock
//     that will not open is the one way out that does nothing (0x0084CA10).
//   * while the socket is there, drain it. A pending announce (+0x30 above
//     nought) is sent first and the flag cleared. Each datagram arrives into
//     0x180 bytes with the sender in a sixteen-byte address and its length
//     in the word beside it, and the ninth byte is cleared before the read
//     so that a datagram without one ends the drain.
//   * 0x0084B770 normalises the sender into a second sixteen bytes, and the
//     two are called the same host when both say AF_INET and the six bytes
//     behind the family match -- `repz cmpsw` over three words at
//     0x0084C6FC. That verdict goes to the entry's +0x19C.
//   * a datagram not opening with 'g', 'E', 'A' is dropped. One whose ninth
//     byte is '?' with nothing behind it is the query, not an answer: every
//     held reply has its deadline pulled in to a second from now.
//   * anything else is an answer, and it is filed by the pair of names at
//     +8 and +0x28 compared without case, plus the word at +4. A match
//     updates the entry it found; no match takes the first entry whose +0x28
//     is empty, clears it and fills in both names and the third string. The
//     update writes the fourth string and the third, the deadline as now
//     plus a second plus two seconds for every unit of the fourth byte, the
//     two addresses as big-endian words, and the sender's text through
//     0x0083F910 into +0x184.
//   * when the socket is gone or the drain runs dry, every entry that has a
//     name is checked: one whose fourth string is empty, or whose deadline
//     is nought or already past, has both its names emptied.
//   * the held list at +0x24 is walked twice. The first walk unlinks and
//     sends every reply whose deadline has reached nought, freeing it; the
//     second sends again every reply whose deadline is behind the clock and
//     pushes that deadline out by a second for every unit of its fourth
//     byte.
//
// Every entry is 0x1A4 bytes and the table runs from +0x28 to +0x2C.

namespace nfs::net {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

inline unsigned Word(const unsigned char* at) {
    unsigned value;
    __builtin_memcpy(&value, at, sizeof value);
    return value;
}

inline unsigned short Half(const unsigned char* at) {
    unsigned short value;
    __builtin_memcpy(&value, at, sizeof value);
    return value;
}

// The four bytes at +4 of an address, most significant first -- the shape
// the original spells out at 0x0084C8A1 and again at 0x0084C8CA.
inline unsigned HostOrder(const unsigned char* address) {
    unsigned value = address[4];
    value = (value << 8) | address[5];
    value = (value << 8) | address[6];
    return (value << 8) | address[7];
}

// `repz cmpsw` over three words: the six bytes behind the family.
inline bool SameEndpoint(const unsigned char* left,
                         const unsigned char* right) {
    for (unsigned i = 0; i < 6u; i += 2u) {
        if (Half(left + 2u + i) != Half(right + 2u + i)) {
            return false;
        }
    }
    return true;
}

// 0x0084B110 -- SocketRecordPrefix::SendPacket.
// 0x0084B1E0 -- SocketRecordPrefix::ReceiveDatagram.
// 0x0084BCB0, ours since time/tick.cpp.
// 0x0084BD10 and 0x0084BDF0, ours since net/lockenter.cpp and
// net/fieldat8cc.cpp.
// 0x0078AF60, ours since msvc/relaynamed.cpp.
// 0x0084C5C0 -- the announce below, reached by address so that a neighbour's
// patch on it is not walked past.
using AnnounceFn = void NFS_REGPARM3(unsigned unusedEax, void* service);

constexpr unsigned kPending = 0x24u;
constexpr unsigned kEntries = 0x28u;
constexpr unsigned kEntriesEnd = 0x2cu;
constexpr unsigned kAnnounce = 0x30u;
constexpr unsigned kSocket = 0x38u;
constexpr unsigned kBroadcast = 0x3cu;
constexpr unsigned kChanges = 0x4cu;

constexpr unsigned kEntryId = 0x04u;
constexpr unsigned kEntryName = 0x08u;
constexpr unsigned kEntryHost = 0x28u;
constexpr unsigned kEntryThird = 0x48u;
constexpr unsigned kEntryFourth = 0x108u;
constexpr unsigned kEntryDeadline = 0x180u;
constexpr unsigned kEntryText = 0x184u;
constexpr unsigned kEntryFrom = 0x194u;
constexpr unsigned kEntryLocalFrom = 0x198u;
constexpr unsigned kEntryLocal = 0x19cu;
constexpr unsigned kEntryNext = 0x1a0u;
constexpr unsigned kEntrySize = 0x1a4u;

constexpr unsigned kPacket = 0x180u;
constexpr unsigned kAddress = 0x10u;
constexpr unsigned kSecond = 0x3e8u;
constexpr unsigned kTwoSeconds = 0x7d0u;

inline char* Text(unsigned char* at) {
    return reinterpret_cast<char*>(at);
}

}  // namespace

void NFS_REGPARM3 SendAnnounce_84c5c0(unsigned /* unread eax */,
                                      void* service) {
    alignas(4) unsigned char packet[kPacket];

    ::nfs::ZeroWordsBlock(packet, kPacket / 4u);
    packet[0] = 'g';
    packet[1] = 'E';
    packet[2] = 'A';
    packet[8] = '?';

    SocketRecordPrefix::SendPacket(
        reinterpret_cast<SocketRecordPrefix*>(At<void*>(service, kSocket)), packet,
                                       static_cast<int>(kPacket), 0,
                                       Bytes(service, kBroadcast),
                                       static_cast<int>(kAddress));
}

int PumpBroadcast_84c630(void* /* conn */, int /* unused */, void* service) {
    if (::nfs::net::SessionLock::TryAcquire(service) == 0) {
        return 0;
    }

    alignas(4) unsigned char payload[kPacket];
    alignas(4) unsigned char from[kAddress];
    alignas(4) unsigned char place[kAddress];

    while (At<void*>(service, kSocket) != nullptr) {
        if (At<int>(service, kAnnounce) > 0) {
            At<int>(service, kAnnounce) = 0;
            ::nfs::Named<AnnounceFn>(&::nfs::net::SendAnnounce_84c5c0)(0u, service);
        }

        int fromLength = static_cast<int>(kAddress);
        payload[8] = 0;
        const int got = SocketRecordPrefix::ReceiveDatagram(
            reinterpret_cast<SocketRecordPrefix*>(At<void*>(service, kSocket)), Text(payload),
            static_cast<int>(kPacket), 0, from, &fromLength);
        if (got <= 0 || payload[8] == 0) {
            break;
        }

        IPv4SocketAddress::ResolveLocalRoute(place, kAddress, from, kAddress);

        int local = 0;
        const unsigned short family = Half(from);
        if (Half(place) == family && family == 2u) {
            local = SameEndpoint(place, from) ? 1 : 0;
        }

        if (payload[0] != 'g' || payload[1] != 'E' || payload[2] != 'A') {
            continue;
        }

        if (payload[8] == '?' && payload[9] == 0) {
            const unsigned due =
                ::nfs::time::TickCount() + kSecond;
            for (void* held = At<void*>(service, kPending); held != nullptr;
                 held = At<void*>(held, kEntryNext)) {
                if (At<unsigned>(held, kEntryDeadline) > due) {
                    At<unsigned>(held, kEntryDeadline) = due;
                }
            }
            continue;
        }

        if (payload[0x28] == 0) {
            continue;
        }

        unsigned char* const begin =
            static_cast<unsigned char*>(At<void*>(service, kEntries));
        unsigned char* const end =
            static_cast<unsigned char*>(At<void*>(service, kEntriesEnd));
        unsigned char* spare = nullptr;
        unsigned char* entry = begin;

        while (entry != end) {
            if (spare == nullptr && entry[kEntryHost] == 0) {
                spare = entry;
            }
            if (::nfs::net::ProtocolAscii::CompareNoCase(
                    Text(payload + 8), Text(entry + kEntryName)) == 0 &&
                ::nfs::net::ProtocolAscii::CompareNoCase(
                    Text(payload + 0x28), Text(entry + kEntryHost)) == 0 &&
                Word(payload + 4) == Word(entry + kEntryId)) {
                break;
            }
            entry += kEntrySize;
        }

        if (entry == end) {
            if (spare == nullptr) {
                continue;
            }
            ::nfs::ZeroWordsBlock(spare, kEntrySize / 4u);
            __builtin_memcpy(spare + kEntryId, payload + 4, 4);
            ::nfs::CopyText(Text(spare + kEntryName), Text(payload + 8));
            ::nfs::CopyText(Text(spare + kEntryHost), Text(payload + 0x28));
            ::nfs::CopyText(Text(spare + kEntryThird), Text(payload + 0x48));
            At<int>(service, kChanges) += 1;
            entry = spare;
        }

        ::nfs::CopyText(Text(entry + kEntryFourth), Text(payload + 0x108));
        ::nfs::CopyText(Text(entry + kEntryThird), Text(payload + 0x48));

        const unsigned now = ::nfs::time::TickCount();
        At<int>(entry, kEntryLocal) = local;
        At<unsigned>(entry, kEntryDeadline) =
            now + static_cast<unsigned>(payload[3]) * kTwoSeconds + kSecond;
        At<unsigned>(entry, kEntryFrom) = HostOrder(from);
        At<unsigned>(entry, kEntryLocalFrom) = HostOrder(place);

        IPv4SocketAddress::Format(from, Text(entry + kEntryText),
                                  static_cast<int>(kAddress));
        At<int>(service, kChanges) += 1;
    }

    const unsigned now = ::nfs::time::TickCount();
    unsigned char* entry =
        static_cast<unsigned char*>(At<void*>(service, kEntries));
    while (entry != At<void*>(service, kEntriesEnd)) {
        if (entry[kEntryHost] != 0) {
            const unsigned due = At<unsigned>(entry, kEntryDeadline);
            if (entry[kEntryFourth] == 0 || due == 0 || now > due) {
                entry[kEntryHost] = 0;
                entry[kEntryName] = 0;
                At<int>(service, kChanges) += 1;
            }
        }
        entry += kEntrySize;
    }

    void** link = &At<void*>(service, kPending);
    while (*link != nullptr) {
        void* const held = *link;
        if (At<unsigned>(held, kEntryDeadline) != 0) {
            link = &At<void*>(held, kEntryNext);
            continue;
        }
        *link = At<void*>(held, kEntryNext);
        At<unsigned char>(held, kEntryFourth) = 0;
        SocketRecordPrefix::SendPacket(
            reinterpret_cast<SocketRecordPrefix*>(At<void*>(service, kSocket)), static_cast<unsigned char*>(held),
            static_cast<int>(kPacket), 0, Bytes(service, kBroadcast),
            static_cast<int>(kAddress));
        ::nfs::memory::HeapFree(held);
    }

    const unsigned again = ::nfs::time::TickCount();
    for (void* held = At<void*>(service, kPending); held != nullptr;
         held = At<void*>(held, kEntryNext)) {
        if (again <= At<unsigned>(held, kEntryDeadline)) {
            continue;
        }
        SocketRecordPrefix::SendPacket(
            reinterpret_cast<SocketRecordPrefix*>(At<void*>(service, kSocket)), static_cast<unsigned char*>(held),
            static_cast<int>(kPacket), 0, Bytes(service, kBroadcast),
            static_cast<int>(kAddress));
        At<unsigned>(held, kEntryDeadline) =
            again + static_cast<unsigned>(At<unsigned char>(held, 3)) * kSecond;
    }

    ::nfs::net::SessionLock::Release(service);
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0084c5c0, nfs::net::SendAnnounce_84c5c0);
NFS_DIAGNOSTIC_CODE(0x0084c5c0, nfs::net::SendAnnounce_84c5c0);
NFS_BIND_CODE(0x0084c630, nfs::net::PumpBroadcast_84c630);
NFS_DIAGNOSTIC_CODE(0x0084c630, nfs::net::PumpBroadcast_84c630);
