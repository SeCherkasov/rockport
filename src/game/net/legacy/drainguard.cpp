#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int NFS_REGPARM3 Drain_83ef10(void* self);
}  // namespace nfs::net



// A re-entry guard around the packet pump Drain_83ef10. No caller is seen
// in the image. Belongs next to net/takepacket.cpp.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0083EF10 (Drain_83ef10, ours): the object in eax, regparm(3).
using Drain83f1d0Fn = int NFS_REGPARM3(void* self);

// 0x0083F1D0, 41 bytes. With the busy word +0x1D4 positive the answer is 0.
// Otherwise the word is set to 1 around one run of the pump (0x0083EF10,
// the object in eax) and cleared after, and the pump's answer is this
// body's. The object in esi, read unwritten; nothing on the stack; bare
// `ret`.
int DrainGuardBody_83f1d0(void* self) {
    if (At<int>(self, 0x1d4) > 0) {
        return 0;
    }
    At<int>(self, 0x1d4) = 1;
    const int answer = ::nfs::Named<Drain83f1d0Fn>(&::nfs::net::Drain_83ef10)(self);
    At<int>(self, 0x1d4) = 0;
    return answer;
}

NFS_TAKE_ESI_CDECL_R(0, int, DrainGuard_83f1d0, (), DrainGuardBody_83f1d0)

}  // namespace nfs::net

NFS_BIND_CODE(0x0083f1d0, nfs::net::DrainGuard_83f1d0);
NFS_DIAGNOSTIC_CODE(0x0083f1d0, nfs::net::DrainGuard_83f1d0);
