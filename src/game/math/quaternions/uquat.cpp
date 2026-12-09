#include "game/math/vectors/vector_normalization.h"
#include "game/math/calculation.h"
#include "game/math/native_transcendentals.h"
#include "game/math/vectors/vector_products.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"

// UQuat, zWorld2.obj.

// zWorld2.obj: the rotation that carries one unit vector onto another.

namespace nfs::world {
// 0x0076C3E0, 240 bytes. Quaternion from two unit vectors. The dot product
// is summed z, y, x at full width and rounded by `fst` at 0x0076C402, but
// the first test reads the wide value: strictly above 0x008955A0 (`test
// ah,0x41; jne`) the identity at 0x008A2FD0 is copied (the original moves
// words; the values are ordinary numbers, so a float copy is the same bits).
// Otherwise the cross product a x b goes to a local (0x00401870). Rounded
// dot below 0x00895400 (`test ah,0x5; jp` at 0x0076C459): the cross with
// w = 0 is normalised in place (0x004885D0, its answer dropped). Otherwise
// r = sqrt(2 * (dot + 1.0)) (0x005C5E80 on the float at 0x0076C495) and
// the answer is cross * (1.0 / r) and w = r * 0x008933D4, each rounded by
// its own fstp. Thiscall (this = result), `ret 0x8`.
void NFS_THISCALL BuildDeltaAxis_76c3e0(float* self, const float* a,
                                        const float* b) {
    return ::nfs::math::WithPrecision([&]<class Real>() {
        const Real wide =
            (static_cast<Real>(a[2]) * b[2] +
             static_cast<Real>(a[1]) * b[1]) +
            static_cast<Real>(a[0]) * b[0];
        volatile float rounded = static_cast<float>(wide);
        if (wide > 0.99999f) {
            self[0] = 0.0f;
            self[1] = 0.0f;
            self[2] = 0.0f;
            self[3] = 1.0f;
            return;
        }
        float axis[3];
        ::nfs::math::VectorProducts::Cross(a, b, axis);
        const float dot = rounded;
        if (dot < -0.99999f) {
            self[0] = axis[0];
            self[1] = axis[1];
            self[2] = axis[2];
            self[3] = 0.0f;
            ::nfs::sweep21::NormaliseFourInPlace(self);
            return;
        }
        const Real shifted =
            static_cast<Real>(dot) + 1.0f;
        const Real root = ::nfs::math::SquareRootRaw(
            static_cast<float>(shifted + shifted));
        const Real scale = 1.0f / root;
        volatile float x = static_cast<Real>(axis[0]) * scale;
        self[0] = x;
        volatile float y = static_cast<Real>(axis[1]) * scale;
        self[1] = y;
        volatile float z = scale * axis[2];
        self[2] = z;
        volatile float w = root * 0.5f;
        self[3] = w;
        });
}

}  // namespace nfs::world

#if defined(__i386__)
NFS_BIND_CODE(0x0076c3e0, nfs::world::BuildDeltaAxis_76c3e0);
NFS_DIAGNOSTIC_CODE(0x0076c3e0, nfs::world::BuildDeltaAxis_76c3e0);

#endif
