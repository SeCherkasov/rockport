#include "core/hook.h"
#include "core/original.h"
#include "game/math/curves/spline_basis.h"

#include <cstddef>

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep06 {
void* Relay_45ed30(void* out, const void* in);
}  // namespace nfs::sweep06



// The spline basis matrices: three 4x4 constants built once and transposed in
// place, at 0x009259D0, 0x00925A10 and 0x00925A50.
//
// They are the Catmull-Rom basis and its first and second derivatives with
// respect to t. The engine stores them transposed and transposes them here, so
// what the code writes is the column-major form and what the renderer ends up
// with is
//
//     M = [[  0,    1,    0,    0 ],
//          [ -0.5,  0,    0.5,  0 ],
//          [  1,   -2.5,  2,   -0.5 ],
//          [ -0.5,  1.5, -1.5,  0.5 ]]
//
// which is the standard basis for p(t) = [1 t t^2 t^3] * M * [P0 P1 P2 P3]^T.
//
// The derivatives follow from that and were checked against it rather than
// taken on trust. Differentiating [1 t t^2 t^3] gives [0 1 2t 3t^2], so M' is M
// with its rows shifted up and scaled by 1, 2, 3 and the last row zeroed;
// M'' is the same again. In the transposed form stored here that shows up as
// the last COLUMN of the first derivative being zero and the last two columns
// of the second being zero. Both hold, in every entry.
//
// The function guards itself with a flag at 0x009257E0 and does nothing on a
// second call. That guard is reproduced rather than dropped: transposing a
// matrix twice puts it back, so without the guard a second call would silently
// leave the renderer with the wrong basis.
//
// The transpose goes through 0x0045ED30, a two-argument wrapper over
// D3DXMatrixTranspose that returns its destination. Each call passes the same
// matrix as source and destination, which D3DX supports.

namespace nfs::math {
namespace {

// The three matrices, in the order they sit in memory and in the column-major
// form the original writes — before the transpose, not after.
const float kBasis[16] = {
     0.0f, -0.5f,  1.0f, -0.5f,
     1.0f,  0.0f, -2.5f,  1.5f,
     0.0f,  0.5f,  2.0f, -1.5f,
     0.0f,  0.0f, -0.5f,  0.5f,
};

const float kBasisFirstDerivative[16] = {
    -0.5f,  2.0f, -1.5f,  0.0f,
     0.0f, -5.0f,  4.5f,  0.0f,
     0.5f,  4.0f, -4.5f,  0.0f,
     0.0f, -1.0f,  1.5f,  0.0f,
};

const float kBasisSecondDerivative[16] = {
     2.0f, -3.0f,  0.0f,  0.0f,
    -5.0f,  9.0f,  0.0f,  0.0f,
     4.0f, -9.0f,  0.0f,  0.0f,
    -1.0f,  3.0f,  0.0f,  0.0f,
};

using SplineMatrix = float[16];
struct alignas(16) SplineBasisMatrices {
    SplineMatrix basis;
    SplineMatrix firstDerivative;
    SplineMatrix secondDerivative;
};
static_assert(sizeof(SplineBasisMatrices) == 0xc0);
static_assert(offsetof(SplineBasisMatrices, firstDerivative) == 0x40);
static_assert(offsetof(SplineBasisMatrices, secondDerivative) == 0x80);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
constinit SplineBasisMatrices splineBasisMatrices{};
constinit unsigned splineBasisBuilt{};
#endif

SplineBasisMatrices& Matrices() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return splineBasisMatrices;
#else
    return *reinterpret_cast<SplineBasisMatrices*>(0x009259d0u);
#endif
}

unsigned& Built() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return splineBasisBuilt;
#else
    return *reinterpret_cast<unsigned*>(0x009257e0u);
#endif
}

void Transpose(SplineMatrix& matrix) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    ::nfs::sweep06::Relay_45ed30(matrix, matrix);
#else
    ::nfs::CodeAt<void*(void*, const void*)>(0x0045ed30u)(matrix, matrix);
#endif
}

}  // namespace

float* DefaultSplineBasis() { return Matrices().basis; }

void BuildSplineBasis() {
    if (Built() != 0u) return;

    auto& matrices = Matrices();
    for (unsigned i = 0; i < 16; ++i) {
        matrices.basis[i] = kBasis[i];
        matrices.firstDerivative[i] = kBasisFirstDerivative[i];
        matrices.secondDerivative[i] = kBasisSecondDerivative[i];
    }

    Transpose(matrices.basis);
    Transpose(matrices.firstDerivative);
    Transpose(matrices.secondDerivative);
    Built() = 1u;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x006490e0, nfs::math::BuildSplineBasis);
NFS_DIAGNOSTIC_CODE(0x006490e0, nfs::math::BuildSplineBasis);
