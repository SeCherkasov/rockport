#include "core/field.h"
#include "core/fill.h"
#if defined(__i386__)
#include "core/hook.h"
#endif
#include "game/math/calculation.h"
#include "game/math/vectors/vector_transform.h"
#include "core/opaque.h"
#include "core/original.h"

// HermiteParameter, zBWare.obj.

namespace nfs::math {
// 0x0045ECA0, 67 bytes. hermite_parameter: the 16-byte aligned vector
// {t*t*t, t*t, t, 1.0} (both powers rounded by their `fstp DWORD`, the cube
// from the wide square) is multiplied by the matrix into the output
// (eMulVector 0x006BD920, cdecl: output, matrix, vector). Cdecl with an
// aligned frame, bare `ret`.
void HermiteParameter_45eca0(float* out, const void* matrix, float t) {
    return WithPrecision([&]<class Real>() {
        alignas(16) float vector[4];
        const Real square = static_cast<Real>(t) * t;
        volatile float cube = square * t;
        volatile float narrow = square;
        vector[0] = cube;
        vector[1] = narrow;
        vector[2] = t;
        vector[3] = 1.0f;
        eMulVector(out, matrix, vector);
    });
}

}  // namespace nfs::math

#if defined(__i386__)
NFS_BIND_CODE(0x0045eca0, nfs::math::HermiteParameter_45eca0);
NFS_DIAGNOSTIC_CODE(0x0045eca0, nfs::math::HermiteParameter_45eca0);

#endif
