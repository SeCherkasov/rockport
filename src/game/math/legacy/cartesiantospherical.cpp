#if defined(__x86_64__)
#include "game/math/calculation.h"
#include "game/math/native_transcendentals.h"
#include "game/math/scalar/tableangle.h"
#include "game/math/scalar/fixedangle.h"
namespace nfs::math {
void CartesianToSpherical_4fc3c0(float* out, float x, float y, float z) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> void {
        const Real square = (static_cast<Real>(x) * x +
                                    static_cast<Real>(y) * y) +
                                    static_cast<Real>(z) * z;
        volatile float length = static_cast<float>(::nfs::SquareRoot(square));
        const int heading = TableAngle(x, y) & 0xffff;
        volatile float ratio = static_cast<float>(static_cast<Real>(z) / length);
        const int pitch = (0x4000 - ArcSine_45dd10(ratio)) & 0xffff;
        out[2] = length;
        out[0] = static_cast<float>(heading);
        out[1] = static_cast<float>(pitch);
    });
}
}
#else
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
int ArcSine_45dd10(float sine);
int TableAngle(float a, float b);
}  // namespace nfs::math



// CartesianToSpherical, zEcstasy.obj.

namespace nfs::math {
// 0x0045DED0 -- bATan, cdecl, two floats, answers a sixteen-bit angle.
using ATan_4fc3c0Fn = int(float x, float y);
// 0x0045DD10 -- bASin, cdecl, one float, answers a sixteen-bit angle.
using ASin_4fc3c0Fn = int(float value);

// 0x004FC3C0, 126 bytes. CartesianToSpherical: the length of (x, y, z) is
// taken wide and rounded once (`fstp` at 0x004FC3E9) into +0x8; +0x0 gets
// the heading bATan(x, y) (0x0045DED0) and +0x4 the angle 0x4000 minus
// bASin(z / length) (0x0045DD10, the quotient rounded by `fstp` at
// 0x004FC40C), both as sixteen-bit turns turned into floats. Cdecl, bare
// `ret`.
void CartesianToSpherical_4fc3c0(float* out, float x, float y, float z) {
    volatile float length = static_cast<float>(
        SquareRoot(static_cast<long double>(x) * x +
                   static_cast<long double>(y) * y +
                   static_cast<long double>(z) * z));
    const int heading =
        ::nfs::Named<ATan_4fc3c0Fn>(&::nfs::math::TableAngle)(x, y) & 0xffff;
    const float spread = length;
    volatile float ratio =
        static_cast<float>(static_cast<long double>(z) / spread);
    const int arc = ::nfs::Named<ASin_4fc3c0Fn>(&::nfs::math::ArcSine_45dd10)(ratio);
    const int pitch = (0x4000 - arc) & 0xffff;
    const float stored = length;
    out[2] = stored;
    out[0] = static_cast<float>(heading);
    out[1] = static_cast<float>(pitch);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x004fc3c0, nfs::math::CartesianToSpherical_4fc3c0);
NFS_DIAGNOSTIC_CODE(0x004fc3c0, nfs::math::CartesianToSpherical_4fc3c0);

#endif
