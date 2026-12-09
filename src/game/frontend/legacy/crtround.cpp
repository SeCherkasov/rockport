#include "game/math/scalar/rounding.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Round, zFEng.obj.

namespace nfs::frontend {
// 0x005C5720, 19 bytes. The float argument widened to double and passed
// to the CRT rounding 0x007C9880; st(0) is its answer. Cdecl, `ret`.
long double Round_5c5720(float value) {
    return math::RoundUp(
        static_cast<double>(value));
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005C5750, 19 bytes. Same as 0x005C5720 with 0x007C99D0. Cdecl, `ret`.
long double Round_5c5750(float value) {
    return math::RoundDown(
        static_cast<double>(value));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005c5720, nfs::frontend::Round_5c5720);
NFS_DIAGNOSTIC_CODE(0x005c5720, nfs::frontend::Round_5c5720);
NFS_BIND_CODE(0x005c5750, nfs::frontend::Round_5c5750);
NFS_DIAGNOSTIC_CODE(0x005c5750, nfs::frontend::Round_5c5750);
