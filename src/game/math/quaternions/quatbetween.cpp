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

// Between, zDynamics.obj.

// Shortest-arc quaternion between two directions (zDynamics.obj).

namespace nfs::car {
// 0x0048AD40, 230 bytes. Writes into `this` the quaternion turning `from`
// onto `to`. A dot product not below 0x0089096C (tested wide, `test ah,0x1`
// + `jne` at 0x0048AD6E: below or unordered goes on) gives the identity. A
// dot product below 0x00895400 (the rounded dot, `test ah,0x5` + `jp` at
// 0x0048ADA8) gives the normalised (axis, 0). Otherwise s = sqrt((dot + 1)
// * 2), the axis over s and s * 0x008933D4. Answers `this`. thiscall,
// `ret 0x8`.
void* NFS_THISCALL Between_48ad40(float* self, const float* from,
                                  const float* to) {
    return ::nfs::math::WithPrecision([&]<class Real>() {
        const Real dot =
            static_cast<Real>(from[2]) * to[2] +
            static_cast<Real>(from[1]) * to[1] +
            static_cast<Real>(from[0]) * to[0];
        volatile float rounded = dot;
        if (dot >= 1.0f) {
            ::nfs::StoreWord(self, 0x8, 0u);
            ::nfs::StoreWord(self, 0x4, 0u);
            ::nfs::StoreWord(self, 0x0, 0u);
            ::nfs::StoreWord(self, 0xc, 0x3f800000u);
            return self;
        }

        alignas(16) float axis[3];
        ::nfs::math::VectorProducts::Cross(from, to, axis);
        const float nearDot = rounded;
        if (nearDot < -0.99999f) {
            // 0x0048ADAD..0x0048ADBF: the axis is copied as words.
            ::nfs::CopyWords(self, axis, 3);
            ::nfs::StoreWord(self, 0xc, 0u);
            ::nfs::sweep21::NormaliseFourInPlace(self);
            return self;
        }

        const Real twice =
            (static_cast<Real>(nearDot) + 1.0f) * 2.0;
        const Real root =
            ::nfs::math::SquareRootRaw(twice);
        const Real inverse = 1.0f / root;
        self[0] = axis[0] * inverse;
        self[1] = axis[1] * inverse;
        self[2] = inverse * axis[2];
        self[3] = root * 0.5f;
        return self;
        });
}

}  // namespace nfs::car

#if defined(__i386__)
NFS_BIND_CODE(0x0048ad40, nfs::car::Between_48ad40);
NFS_DIAGNOSTIC_CODE(0x0048ad40, nfs::car::Between_48ad40);

#endif
