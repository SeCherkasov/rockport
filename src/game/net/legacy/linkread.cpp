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



// The raw read of a connected link, the reading twin of Write_854fc0
// (net/linkwrite.cpp, belongs next to it; the two differ only in the
// call target and could share a template on it).

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0084BCB0 (TickCount, ours in time/tick.cpp): cdecl, nothing.

// 0x00854FF0, 41 bytes. The length arrives in eax, the buffer in ecx and
// the link in edi. Reads from the link's stream (+0x00) through 0x0085A5D0;
// when something came in (signed `jle` skips), the deadline at +0x648
// becomes the tick count (0x0084BCB0) plus the interval at +0x644. The
// read's answer is this body's. cdecl, bare `ret`. No caller in the image.
int ReadBody_854ff0(int length, char* out, unsigned char* link) {
    const int got = ::nfs::net::TransportStream::Read(
        At<void*>(link, 0x0), out, length);
    if (got > 0) {
        At<unsigned>(link, 0x648) =
            ::nfs::time::TickCount() +
            At<unsigned>(link, 0x644);
    }
    return got;
}

NFS_TAKE_EAX_ECX_EDI_CDECL_R(0, int, Read_854ff0, (), ReadBody_854ff0)

}  // namespace nfs::net

NFS_BIND_CODE(0x00854ff0, nfs::net::Read_854ff0);
NFS_DIAGNOSTIC_CODE(0x00854ff0, nfs::net::Read_854ff0);
