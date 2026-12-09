#if defined(__x86_64__)
#include "game/math/scalar/sine.h"
namespace nfs::math {
Calculation Sine_5b0f80(float radians) {
    return SineOfRadians(radians);
}
}

#else
#include "core/hook.h"
#include "core/original.h"
#include "game/math/scalar/sine.h"

namespace nfs::math {
using SineOfRadiansFn = decltype(::nfs::math::SineOfRadians);
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// zFEng.obj: a five-byte relay into the sine of radians 0x0045DBD0
// (math/tableangle.cpp, SineOfRadians). Nothing in the image refers to it.

namespace nfs::math {

// 0x0045DBD0: cdecl, one float, bare `ret`; answers in st(0).
using Sine5b0f80Fn = long double(float radians);

// 0x005B0F80, 5 bytes. `jmp 0x0045DBD0`. Cdecl, `ret` (the target's).
long double Sine_5b0f80(float radians) {
    return ::nfs::Named<::nfs::math::SineOfRadiansFn>(&::nfs::math::SineOfRadians)(radians);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x005b0f80, nfs::math::Sine_5b0f80);
NFS_DIAGNOSTIC_CODE(0x005b0f80, nfs::math::Sine_5b0f80);

#endif
