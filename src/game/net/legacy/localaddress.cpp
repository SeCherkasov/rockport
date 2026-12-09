#include "game/net/transport/ipv4_socket_address.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int NFS_STDCALL CloseSocket_86215e(unsigned socket);
int NFS_STDCALL GetHostName_8621b8(char* name, int length);
int NFS_STDCALL WSAGetLastError_862116();
unsigned NFS_STDCALL Socket_86212e(int family, int type, int protocol);
void* NFS_STDCALL GetHostByName_8621b2(const char* name);
}  // namespace nfs::net



// 0x0084B770, 488 bytes. cdecl -- bare `ret` at 0x0084B7A7, 0x0084B926 and
// 0x0084B957 -- with four stack words: the place to write, its length, the
// address to route to, and that address's length. The two lengths have to
// agree; they do not, and the answer is -1.
//
// The job is to fill in the local address the machine would use to reach the
// given one. The answer is 0 when the work was done -- including when every
// way of finding the address came up empty -- and -3 when the address handed
// in is not an internet one, in which case the place is filled with nothing
// instead.
//
// Everything below runs against the winsock thunks the original calls by
// address: 0x0086212E socket, 0x008621BE WSAIoctl, 0x00862116 WSAGetLastError,
// 0x00862176 bind, 0x008621AC getsockname, 0x008621B8 gethostname,
// 0x008621B2 gethostbyname, 0x0086215E closesocket.
//
// The address handed in is copied over the place whole, and then the four
// bytes at +0x04 of it are cleared -- that is the field the rest of the body
// fills in, and the four ways of filling it are tried in order, each only
// while those four bytes are still nothing.
//
//   The routing query, but only when 0x009C36F8 says winsock is at 2.0 or
//   later. A query that answers the loopback 0x7F000001 is thrown away and
//   the address handed in is used instead.
//
//   A bind of the address handed in, and then getsockname of what that bound.
//
//   The first address of the machine's own host entry.
//
// The four bytes are read back as four bytes and put together big end first
// each time, which is why they are written here a word at a time through
// StoreWord: the same four bytes are two types at one address.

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

using SocketFn = unsigned NFS_STDCALL(int family, int type, int protocol);
using IoctlFn = int NFS_STDCALL(unsigned socket, unsigned code, const void* in,
                                unsigned in_size, void* out, unsigned out_size,
                                unsigned* written, void* overlapped,
                                void* completion);
using LastErrorFn = int NFS_STDCALL();
using BindFn = int NFS_STDCALL(unsigned socket, const void* name,
                               unsigned length);
using SockNameFn = int NFS_STDCALL(unsigned socket, void* name,
                                   unsigned* length);
using HostNameFn = int NFS_STDCALL(char* name, int room);
using HostEntryFn = void* NFS_STDCALL(const char* name);
using CloseFn = int NFS_STDCALL(unsigned socket);

constexpr auto kVersion = NFS_DATA_LOCATION(bss_009C36F8);
constexpr unsigned kRouteQuery = 0xc8000014u;
constexpr unsigned kLoopback = 0x7f000001u;

// The four bytes at +0x04 read back as one number, big end first, the way the
// original puts them together at 0x0084B851, 0x0084B878 and 0x0084B8C5.
unsigned Composed(void* place) {
    const unsigned char* const byte =
        static_cast<const unsigned char*>(place) + 4;
    unsigned value = byte[0];
    value = (value << 8) | byte[1];
    value = (value << 8) | byte[2];
    return (value << 8) | byte[3];
}

}  // namespace

int IPv4SocketAddress::ResolveLocalRoute(void* place, unsigned length, const void* to,
                               unsigned to_length) {
    if (length != to_length) {
        return -1;
    }
    if (*static_cast<const unsigned short*>(to) != 2u) {
        ::nfs::FillBlock(place, 0u, length);
        return -3;
    }

    ::nfs::CopyBlock(place, to, length);
    At<unsigned char>(place, 0x7) = 0u;
    At<unsigned char>(place, 0x6) = 0u;
    At<unsigned char>(place, 0x5) = 0u;
    At<unsigned char>(place, 0x4) = 0u;

    const unsigned socket = ::nfs::Named<SocketFn>(&::nfs::net::Socket_86212e)(2, 2, 0);
    if (socket == 0xffffffffu) {
        return 0;
    }

    if (Global<int>(NFS_LOCATION_ADDRESS(kVersion)) >= 0x200) {
        unsigned probe[4];
        probe[0] = 0u;
        probe[1] = 0u;
        probe[2] = 0u;
        probe[3] = 0u;
        // The original hands the count of bytes back into its own second
        // argument slot, which it has no further use for.
        unsigned written = to_length;
        if (::nfs::CodeAt<IoctlFn>(0x008621beu)(socket, kRouteQuery, to,
                                                to_length, probe, 0x10u,
                                                &written, nullptr,
                                                nullptr) >= 0) {
            ::nfs::StoreWord(place, 0x4, probe[1]);
        } else {
            ::nfs::Named<LastErrorFn>(&::nfs::net::WSAGetLastError_862116)();
        }
        if (Composed(place) == kLoopback) {
            ::nfs::StoreWord(place, 0x4, At<unsigned>(const_cast<void*>(to),
                                                      0x4));
        }
    }

    if (Composed(place) == 0u &&
        ::nfs::CodeAt<BindFn>(0x00862176u)(socket, to, to_length) == 0) {
        unsigned bound[4];
        unsigned room = to_length;
        if (::nfs::CodeAt<SockNameFn>(0x008621acu)(socket, bound, &room) == 0) {
            ::nfs::StoreWord(place, 0x4, bound[1]);
        }
    }

    if (Composed(place) == 0u) {
        char host[0x100];
        ::nfs::Named<HostNameFn>(&::nfs::net::GetHostName_8621b8)(host, 0x100);
        void* const entry = ::nfs::Named<HostEntryFn>(&::nfs::net::GetHostByName_8621b2)(host);
        if (entry != nullptr) {
            ::nfs::StoreWord(place, 0x4,
                             **At<unsigned**>(entry, 0xc));
        }
    }

    ::nfs::Named<CloseFn>(&::nfs::net::CloseSocket_86215e)(socket);
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0084b770, nfs::net::IPv4SocketAddress::ResolveLocalRoute);
NFS_DIAGNOSTIC_CODE(0x0084b770, nfs::net::IPv4SocketAddress::ResolveLocalRoute);
