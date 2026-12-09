#include "game/math/calculation.h"
#if defined(__x86_64__)
#include "platform/render/math.h"
#endif
#if defined(__i386__)
#include "core/hook.h"
#include "core/original.h"
#endif

namespace nfs::world {
void* eMulMatrix(void* result, const void* left, const void* right);;
using eMulMatrixFn = void*(void* result, const void* left, const void* right);;
}  // namespace nfs::world

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
namespace {
template<class Fn> Fn* VectorEntry(Fn* function) {
#if defined(__i386__)
    return ::nfs::Named<Fn>(function);
#else
    return function;
#endif
}
}

void fInvertMatrix(float* destination, const float* source);
}  // namespace nfs::math
namespace nfs::world {
}  // namespace nfs::world



// 0x0045EA70 -- the coefficients of a cubic that meets four samples.
//
// It builds the Vandermonde matrix of the four abscissae, inverts it, and
// folds the result through two constant matrices: the Hermite basis and the
// matrix that reads a cubic's value and slope at both ends. What comes out
// multiplies the caller's own matrix.

namespace nfs::math {
namespace {

// 0x0045E610 inverts a four-by-four in place-free form: the answer goes to
// the first argument, the source is the second, and it hands nothing back.
// The original recovered the answer's address from edx, which it had loaded
// before the call and which the callee never writes; here the address is
// simply the local's.
using InvertFn = void(float* answer, const float* source);
// 0x006BD900 relays to the import at 0x007E7D5E -- D3DXMatrixMultiply, which
// writes all sixty-four bytes of its destination. Every destination below is
// a whole matrix for that reason.
using MultiplyFn = void* (float* answer, const float* left, const float* right);

// The Hermite basis, in the original's order.
const float kHermite[16] = {
     2.0f, -2.0f,  1.0f,  1.0f,
    -3.0f,  3.0f, -2.0f, -1.0f,
     0.0f,  0.0f,  1.0f,  0.0f,
     1.0f,  0.0f,  0.0f,  0.0f,
};

// Value at zero, value at one, slope at zero, slope at one.
const float kEndpoints[16] = {
    0.0f, 0.0f, 0.0f, 1.0f,
    1.0f, 1.0f, 1.0f, 1.0f,
    0.0f, 0.0f, 1.0f, 0.0f,
    3.0f, 2.0f, 1.0f, 0.0f,
};

// One row of the Vandermonde matrix: the cube, the square, the value, one.
//
// The cube is `t * (t * t)` with the square kept at eighty bits, which is what
// `fld; fmul; fld; fmul st,st(1)` does: only the two `fstp DWORD PTR` round,
// and they round the answers, not the intermediate. Squaring first in float
// would answer differently at the boundary.
inline void FillPowers(float* row, float t) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Calculation;
#endif
    const Real square = static_cast<Real>(t) * t;
    row[0] = static_cast<float>(static_cast<Real>(t) * square);
    row[1] = static_cast<float>(square);
    row[2] = t;
    row[3] = 1.0f;
#if defined(__x86_64__)
    });
#endif
}

}  // namespace

// 0x0045EA70. Six arguments on the stack, none of them taken off by the body.
void hermite_basis(float* answer, const float* right, float x,
                                  float y, float z, float w) {
    float powers[16];
    FillPowers(powers + 0, x);
    FillPowers(powers + 4, y);
    FillPowers(powers + 8, z);
    FillPowers(powers + 12, w);

    float inverse[16];
    VectorEntry<InvertFn>(&::nfs::math::fInvertMatrix)(inverse, powers);

    // The first product lands back on the powers, which are finished with.
#if defined(__i386__)
    VectorEntry<::nfs::world::eMulMatrixFn>(&::nfs::world::eMulMatrix)(powers, kEndpoints, inverse);
#else
    platform::render::MatrixMultiply(powers, kEndpoints, inverse);
#endif

    float folded[16];
#if defined(__i386__)
    VectorEntry<::nfs::world::eMulMatrixFn>(&::nfs::world::eMulMatrix)(folded, kHermite, powers);
    VectorEntry<::nfs::world::eMulMatrixFn>(&::nfs::world::eMulMatrix)(answer, folded, right);
#else
    platform::render::MatrixMultiply(folded, kHermite, powers);
    platform::render::MatrixMultiply(answer, folded, right);
#endif
}

}  // namespace nfs::math

#if defined(__i386__)
NFS_BIND_CODE(0x0045ea70, nfs::math::hermite_basis);
NFS_DIAGNOSTIC_CODE(0x0045ea70, nfs::math::hermite_basis);

#endif
