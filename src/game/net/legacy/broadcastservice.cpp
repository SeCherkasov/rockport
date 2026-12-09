#include "game/net/transport/broadcast_registry.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/allocation/network_heap.h"
#include "game/net/transport/socketrecordprefix.h"
#include "game/net/transport/session_lock.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// 0x0084D1B0 -- 391 bytes, cdecl, bare `ret`, one stack word: the number of
// entries the service is to hold, read at [esp+0x34] behind four pushes.
// Callers: 0x0083E650, 0x0083EB80, 0x0083ECA0 and 0x0083ECF0.
//
// The 0x24 of frame carries the /GS cookie in its last word -- ds:0x00906980
// into [esp+0x20] at 0x0084D1B8, back into ecx for 0x007D6CB0 at all three
// exits. That is the compiler's guard, not behaviour, and it is left out
// here for the same reason an MSVC exception frame is.
//
// The service is a singleton: ds:0x009C3878 holds it and ds:0x009C3874
// counts the holders. A second call only steps the count and answers the
// service already there (0x0084D1C8) -- eax still carries it.
//
// Building one:
//
//   * 0x50 bytes from 0x0078AF30, zeroed by the 0x14-word run at
//     0x0084D203. A refusal answers null and leaves the singleton alone.
//   * the entry array, 0x1A4 bytes each and never fewer than four entries
//     (0x0084D1F8). Its base goes to +0x28 and its end to +0x2C, and the
//     whole of it is zeroed by the word-then-byte pair at 0x0084D24F --
//     the block form, because the count is not known to be a multiple of
//     four. A refusal frees the 0x50 and answers null.
//   * a datagram socket record from 0x0084AE70 (AF_INET, SOCK_DGRAM, 0).
//     A refusal frees the 0x50 -- through the `push esi` at 0x0084D271 that
//     the success path spends on 0x0084BCC0 instead -- and answers null.
//   * only now do the two globals take the service and the count of one.
//   * 0x0084BCC0 makes the service's own critical section and 0x0084BD60
//     takes it; everything below happens inside it.
//   * the socket is bound to AF_INET port 9999 on INADDR_ANY. The sixteen
//     bytes are assembled in the frame at 0x0084D292..0x0084D2B0, the port
//     as the two bytes 0x27 0x0F -- 9999 the way the wire wants it.
//   * +0x3C takes the same sixteen bytes with INADDR_BROADCAST in place of
//     the address, and the original builds only the first eight of them on
//     the stack (0x0084D2BC..0x0084D2E6) and writes the other two words as
//     plain zeroes.
//   * +0x30 takes 1, +0x38 the socket record, +0x4C took 1 back at
//     0x0084D262, and 0x0084B560 puts (2, 0x64, the service, 0x0084C630)
//     into the socket record's own +0x3C..+0x4C.
//
// The lock goes away, 0x0084C5C0 runs on the service -- it takes it in edx,
// which nothing wrote first (`lea eax,[edx+0x3c]` at 0x0084C5E8) -- and the
// service is the answer.

namespace nfs::net {
namespace {

// 0x0084C5C0 -- the service in edx, nothing on the stack. Still the game's.
NFS_PASS_EDX_CDECL_R(0, void, Announce_84c5c0, (void*), 0x0084c5c0u)

// 0x0078AF60 -- cdecl, one stack word. Ours: nfs::memory::HeapFree.
// 0x0084AE70 -- cdecl, three stack words. Ours:
// SocketRecordPrefix::Open.
// 0x0084BCC0 -- cdecl, one stack word. Ours: ::nfs::net::SessionLock::Initialize.
// 0x0084BD60 and 0x0084BDF0 -- cdecl, one stack word. Ours:
// nfs::net::SessionLock::Acquire and ::nfs::net::SessionLock::Release.
// 0x0084B560 -- cdecl, five stack words. Ours: SocketRecordPrefix::ConfigureNotifications.

constexpr auto kService = NFS_DATA_LOCATION(bss_009C3878);
constexpr auto kHolders = NFS_DATA_LOCATION(bss_009C3874);

// The eight bytes assembled at 0x0084D2BC..0x0084D2E6: AF_INET in the first
// word, the port bytes 0x27 0x0F in the second, INADDR_BROADCAST behind
// them.
constexpr unsigned kBroadcastHead = 0x0f270002u;
constexpr unsigned kBroadcastAddress = 0xffffffffu;

// The receive callback 0x0084B560 files with the socket record.
constexpr unsigned kReceiver = 0x0084c630u;

struct Address {
    unsigned short family;
    unsigned short port;
    unsigned host;
    unsigned tail[2];
};

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

BroadcastRegistry* BroadcastRegistry::Acquire(int wanted) {
    auto* const existing = Global<BroadcastRegistry*>(NFS_LOCATION_ADDRESS(kService));
    if (existing != nullptr) {
        *reinterpret_cast<int*>(NFS_LOCATION_ADDRESS(kHolders)) += 1;
        return existing;
    }

    auto* const service = static_cast<BroadcastRegistry*>(
        ::nfs::memory::AllocateNetworkBlock(0x50u));
    if (service == nullptr) {
        return nullptr;
    }
    ::nfs::ZeroWordsBlock(service, 0x14u);

    int entries = wanted;
    if (entries < 4) {
        entries = 4;
    }
    const unsigned bytes = static_cast<unsigned>(entries) * 0x1a4u;

    void* const table = ::nfs::memory::AllocateNetworkBlock(bytes);
    At<void*>(service, 0x28) = table;
    if (table == nullptr) {
        ::nfs::memory::HeapFree(service);
        return nullptr;
    }

    At<void*>(service, 0x2c) = static_cast<unsigned char*>(table) + bytes;
    ::nfs::FillBlock(table, 0u, bytes);

    At<int>(service, 0x4c) = 1;

    void* const socket = SocketRecordPrefix::Open(2, 2, 0);
    if (socket == nullptr) {
        ::nfs::memory::HeapFree(service);
        return nullptr;
    }

    *reinterpret_cast<BroadcastRegistry**>(NFS_LOCATION_ADDRESS(kService)) = service;
    *reinterpret_cast<int*>(NFS_LOCATION_ADDRESS(kHolders)) = 1;

    ::nfs::net::SessionLock::Initialize(service);
    ::nfs::net::SessionLock::Acquire(service);

    Address local;
    local.port = 0;
    local.family = 2;
    local.host = 0;
    local.tail[0] = 0;
    local.tail[1] = 0;
    local.port = 0x0f27;  // the bytes 0x27 0x0F, in that order
    SocketRecordPrefix::BindLocal(static_cast<SocketRecordPrefix*>(socket), &local, 0x10);

    At<unsigned>(service, 0x3c) = kBroadcastHead;
    At<unsigned>(service, 0x40) = kBroadcastAddress;
    At<unsigned>(service, 0x44) = 0u;
    At<unsigned>(service, 0x48) = 0u;

    At<int>(service, 0x30) = 1;
    At<void*>(service, 0x38) = socket;

    SocketRecordPrefix::ConfigureNotifications(
        static_cast<SocketRecordPrefix*>(socket), 2u, 0x64u, service,
        CodeAddress<NfsCodePtr>(kReceiver));

    ::nfs::net::SessionLock::Release(service);
    Announce_84c5c0(service);
    return service;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0084d1b0, nfs::net::BroadcastRegistry::Acquire);
NFS_DIAGNOSTIC_CODE(0x0084d1b0, nfs::net::BroadcastRegistry::Acquire);
