#include "game/math/scalar/fixed_point16_scale.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void* eMulVector3(void* result, const void* matrix, const void* vector);;
using eMulVector3Fn = void*(void* result, const void* matrix, const void* vector);;
}  // namespace nfs::math

namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);;
using CopyMatrix4x4_444fe0Fn = void(void* destination, const void* source);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// BuildTransform, zWorld.obj.

// 0x0073CAD0 -- the transform 0x00729120 asks for, built from a basis, an
// angle and the object's own axis.
//
// Four arguments, all on the stack behind an aligned frame: the object at
// [ebp+0x8], the matrix to fill at [ebp+0xC], an angle at [ebp+0x10] and the
// basis to copy at [ebp+0x14].
//
// What it does, in the order the original does it:
//
//   * copies the sixteen cells of the basis into a local through 0x00444FE0;
//   * turns the angle into sixteen-bit turns -- add the cell at 0x009B0A50,
//     times the 65536 at 0x00893348, truncate through _ftol, divide by 360
//     (MSVC spelled the divide with the magic 0xB60B60B7 and the `shr`/`add`
//     behind it is the sign correction that truncates toward zero) -- and
//     asks 0x0045DB30 for the curve at that turn, scaled by the 1.5 at
//     0x00904AE8;
//   * fills the caller's matrix with the identity;
//   * puts (1, 0, 0) into the three cells at 0x009B3510 and, when the object
//     carries a holder at +0x68, replaces it with the normalised vector
//     0x0045F490 makes of the holder's +0x36B0;
//   * negates cells 1 and 4 of the local basis, clears its last row to
//     (0, 0, 0, 1), and runs the axis through it. 0x006BD940 hands its
//     arguments to the d3dx9_26 thunk at 0x007E7D6A in the order (first,
//     third, second), so the call below reads pOut = pV = 0x009B3510 and
//     pM = the local basis;
//   * turns the scaled curve into turns the same way and hands the axis and
//     that angle to 0x006BD980 and then to 0x006BDD20.
//
// All six callees are cdecl: the nine pushes of the tail are taken back in
// one `add esp,0x24` at 0x0073CC0C, which only adds up if none of them
// cleaned its own.
//
// The one place the original rounds is `fstp DWORD PTR [esp+0x18]` at
// 0x0073CB2D, whose four bytes are read back at 0x0073CBD4 and multiplied
// again. A plain `const float` does not round at -O3, so the slot is spelled
// out.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


// 0x00444FE0 -- bare `ret`, two stack arguments; sixteen cells, +0x00 to
// +0x3C.
using CopyBasisFn = void(float* destination, const void* source);

// 0x0045DB30 -- bare `ret`, one stack argument, the answer left on the
// register stack. The caller's very next instruction is `fmul`, so it is used
// at full width.
using CurveFn = long double(int turns);

// 0x0045F490 -- bare `ret`, two stack arguments.
using NormaliseFn = void(void* destination, const void* source);

// 0x006BD940 -- bare `ret`, three stack arguments; a forwarder into the
// d3dx9_26 thunk at 0x007E7D6A.
using TransformFn = void* (void* first, void* second, void* third);

// 0x006BD980 and 0x006BDD20 -- bare `ret`, three stack arguments each.
using AxisAngleFn = void(void* matrix, const void* axis, int turns);
using ComposeFn = void* (void* destination, void* source, int turns);

// The scratch axis has three input cells; D3DXVec3Transform writes a fourth
// FLOAT component at +0x0C. The address the
// two calls pass by value.
inline constexpr auto kAxis = NFS_DATA_LOCATION(bss_009B3510);

}  // namespace

// 0x0073CAD0, 325 bytes. cdecl, bare `ret`, four stack arguments, no answer.
void BuildTransform_73cad0(void* subject, float* matrix, int angle,
                           const void* basisSource) {
    alignas(16) float basis[16];
    ::nfs::Named<::nfs::math::CopyMatrix4x4_444fe0Fn>(&::nfs::math::CopyMatrix4x4_444fe0)(basis, basisSource);

    long double turned = static_cast<long double>(angle);
    turned = turned + Global<const float>(NFS_AT(bss_009B0A50));
    turned = turned * Global<const float>(::nfs::math::FixedPoint16ScaleAddress());

    long double curve =
        ::nfs::CodeAt<CurveFn>(0x0045db30u)(::nfs::math::IntegerConversion::ToInt32(turned) / 360);
    curve = curve * Global<const float>(NFS_AT(data_00904AE8));
    volatile float slot = static_cast<float>(curve);
    const float lifted = slot;

    matrix[0] = 1.0f;
    matrix[1] = 0.0f;
    matrix[2] = 0.0f;
    matrix[3] = 0.0f;
    matrix[4] = 0.0f;
    matrix[5] = 1.0f;
    matrix[6] = 0.0f;
    matrix[7] = 0.0f;
    matrix[8] = 0.0f;
    matrix[9] = 0.0f;
    matrix[10] = 1.0f;
    matrix[11] = 0.0f;
    matrix[12] = 0.0f;
    matrix[13] = 0.0f;
    matrix[14] = 0.0f;
    matrix[15] = 1.0f;

    NFS_OBJ(bss_009B3510, .field_00) = 1.0f;
    NFS_OBJ(bss_009B3510, .field_04) = 0.0f;
    NFS_OBJ(bss_009B3510, .field_08) = 0.0f;

    void* const holder = At<void*>(subject, 0x68u);
    if (holder != nullptr) {
        ::nfs::CodeAt<NormaliseFn>(0x0045f490u)(
            reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kAxis)),
            static_cast<unsigned char*>(holder) + 0x36b0u);
    }

    basis[4] = -basis[4];
    basis[1] = -basis[1];
    basis[12] = 0.0f;
    basis[13] = 0.0f;
    basis[14] = 0.0f;
    basis[15] = 1.0f;

    ::nfs::Named<::nfs::math::eMulVector3Fn>(&::nfs::math::eMulVector3)(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kAxis)),
                                            basis,
                                            reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kAxis)));

    const int spin =
        ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(lifted) *
                           Global<const float>(::nfs::math::FixedPoint16ScaleAddress())) /
        360;
    ::nfs::CodeAt<AxisAngleFn>(0x006bd980u)(
        matrix, reinterpret_cast<const void*>(NFS_LOCATION_ADDRESS(kAxis)), spin);
    ::nfs::CodeAt<ComposeFn>(0x006bdd20u)(matrix, matrix, spin);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0073cad0, nfs::world::BuildTransform_73cad0);
NFS_DIAGNOSTIC_CODE(0x0073cad0, nfs::world::BuildTransform_73cad0);
