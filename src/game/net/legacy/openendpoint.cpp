#include "game/net/transport/socketrecordprefix.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/transport/ipv4_socket_address.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void NFS_REGPARM3 HashTail_84fc80(const char* text, int , int , void* self);
}  // namespace nfs::net



// Opening the datagram endpoint of a connection from a text address
// "a.b.c.d:port:alternate": the caller is 0x00851720 (unknown/
// sweeptimersslot.cpp); the socket record comes from net/makesocketrecord.cpp
// and the bind is 0x00850EC0.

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

// 0x00850EC0 takes the connection in ecx (`mov esi,ecx` at 0x00850EC9) and
// the socket record in ebx (`push ebx` at 0x00850ED8, never written), and
// the local socket address as one stack word; the caller cleans (the
// `add esp,0x8` at 0x008514C0 takes it with the next call's word); the
// answer in eax is kept (`mov ebx,eax` at 0x008514B6).
NFS_PASS_ECX_EBX_CDECL_R(1, int, Bind_851410Call,
                         ([[maybe_unused]] void* address,
                          [[maybe_unused]] void* connection,
                          [[maybe_unused]] void* socket),
                         0x00850ec0u)

}  // namespace

// 0x0084AE70, cdecl, three words: a socket record, or null.
// 0x0084FC80, ours in net/rings.cpp: regparm(3), the text in eax, the
// connection as one stack word.
using Hash851410Fn = void NFS_REGPARM3(const char* text, int unusedEdx,
                                       int unusedEcx, void* connection);
// 0x007D6CB0, the frame cookie check: thiscall, the saved cookie in ecx.

// 0x00851410, 313 bytes. The text is parsed (0x0083FBB0) into an address,
// a port and an alternate port; without the port the answer is -3. A local
// IPv4 address with that port (network order) and nothing else is built
// on the stack, a datagram socket record made (0x0084AE70 with 2, 2, 0),
// -4 without one, and the connection bound to it (0x00850EC0); the tail of
// the text is hashed into the connection (0x0084FC80). A bind answering 0
// with a non-zero address stores the remote address at +0x84: family 2,
// the port the alternate or else the port plus one, the address big-endian
// at +0x88, +0x8C and +0x90 cleared (0x008514CF..0x0085152A). In every
// case past the socket +0xE0 is cleared and the bind's answer returned.
// The frame cookie (0x00906980) is checked on each exit. Cdecl, two words
// (connection, text), bare `ret`.
int Open_851410(void* connection, const char* text) {
    const unsigned cookie = runtime::StackCookie::Capture();
    int first;
    unsigned address;
    int second;
    unsigned char local[0x10];
    At<unsigned short>(local, 0x0) = 2;
    At<unsigned short>(local, 0x2) = 0;
    At<unsigned>(local, 0x4) = 0;
    At<unsigned>(local, 0x8) = 0;
    At<unsigned>(local, 0xc) = 0;
    const int parts = IPv4SocketAddress::ParseFields(
        &address, &first, &second, text);
    if ((parts & 2) == 0) {
        runtime::StackCookie::Check(cookie);
        return -3;
    }
    At<unsigned char>(local, 0x2) = static_cast<unsigned char>(first >> 8);
    At<unsigned char>(local, 0x3) = static_cast<unsigned char>(first);
    void* const socket = SocketRecordPrefix::Open(2, 2, 0);
    if (socket == nullptr) {
        runtime::StackCookie::Check(cookie);
        return -4;
    }
    const int bound = Bind_851410Call(local, connection, socket);
    ::nfs::Named<Hash851410Fn>(&::nfs::net::HashTail_84fc80)(text, 0, 0, connection);
    if (bound == 0 && address != 0) {
        int port = second;
        if (port == 0)
            port = first + 1;
        At<unsigned char>(connection, 0x8b) =
            static_cast<unsigned char>(address);
        At<unsigned char>(connection, 0x8a) =
            static_cast<unsigned char>(address >> 8);
        At<unsigned char>(connection, 0x89) =
            static_cast<unsigned char>(address >> 16);
        At<unsigned char>(connection, 0x88) =
            static_cast<unsigned char>(address >> 24);
        At<unsigned short>(connection, 0x84) = 2;
        At<unsigned>(connection, 0x8c) = 0;
        At<unsigned>(connection, 0x90) = 0;
        At<unsigned char>(connection, 0x86) =
            static_cast<unsigned char>(port >> 8);
        At<unsigned char>(connection, 0x87) = static_cast<unsigned char>(port);
    }
    At<unsigned>(connection, 0xe0) = 0;
    runtime::StackCookie::Check(cookie);
    return bound;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00851410, nfs::net::Open_851410);
NFS_DIAGNOSTIC_CODE(0x00851410, nfs::net::Open_851410);
