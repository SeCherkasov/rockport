#include "game/net/transport/transport_stream.h"
#include "game/time/clock.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::time {
unsigned TickCount();
}  // namespace nfs::time



// The raw write of a connected link: the same steps Send_855320
// (dead/send.cpp) takes after its state checks.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00854FC0, 41 bytes. The length arrives in eax, the body in ecx and the
// link in edi. Writes the body on the link's stream (+0x00) through
// 0x0085A550 (cdecl, three words); when something went out (signed `jle`
// skips), the deadline at +0x648 becomes the tick count (0x0084BCB0) plus
// the interval at +0x644. cdecl, bare `ret`, the write's answer in eax. No
// caller in the image.

int WriteBody_854fc0(int length, const char* body, unsigned char* link) {
    const int sent = ::nfs::net::TransportStream::Write(
        At<void*>(link, 0x0), body, length);
    if (sent > 0) {
        At<unsigned>(link, 0x648) =
            ::nfs::time::TickCount() +
            At<unsigned>(link, 0x644);
    }
    return sent;
}

NFS_TAKE_EAX_ECX_EDI_CDECL_R(0, int, Write_854fc0,
                             ([[maybe_unused]] int length,
                              [[maybe_unused]] const char* body,
                              [[maybe_unused]] unsigned char* link),
                             WriteBody_854fc0)

}  // namespace nfs::net

NFS_BIND_CODE(0x00854fc0, nfs::net::Write_854fc0);
NFS_DIAGNOSTIC_CODE(0x00854fc0, nfs::net::Write_854fc0);
