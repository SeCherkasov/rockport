#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void SetLimit_83e5e0(void* self, unsigned key, int value);
}  // namespace nfs::net



// A guarded setting of the transport, the object and value handed in
// registers; belongs next to net/transport.cpp (SetLimit_83e5e0).

namespace nfs::net {
namespace {

// 0x0083E5E0 (net/transport.cpp, SetLimit_83e5e0): (self, four-character
// key, value), cdecl, three words (`add esp,0xc` after); no answer read.
using SetLimit85c050Fn = void(void* self, unsigned key, int value);

// 0x0085C050, 20 bytes. A zero value does nothing (`test eax,eax; je` to
// the `ret`); otherwise the setting keyed by the one stack word takes it
// through 0x0083E5E0. Value in eax, object in ecx, both read before any
// write; cdecl, bare `ret`. No call site or reference remains in the image,
// so nothing reads what eax is left holding.
void SetIfAnyBody_85c050(int value, void* self, unsigned key) {
    if (value == 0) {
        return;
    }
    ::nfs::Named<SetLimit85c050Fn>(&::nfs::net::SetLimit_83e5e0)(self, key, value);
}

}  // namespace

NFS_TAKE_EAX_ECX_CDECL_R(1, void, SetIfAny_85c050,
                         ([[maybe_unused]] int value,
                          [[maybe_unused]] void* self,
                          [[maybe_unused]] unsigned key),
                         SetIfAnyBody_85c050)

}  // namespace nfs::net

NFS_BIND_CODE(0x0085c050, nfs::net::SetIfAny_85c050);
NFS_DIAGNOSTIC_CODE(0x0085c050, nfs::net::SetIfAny_85c050);
