#include "game/math/native_exponent.h"
#include "game/math/calculation.h"
#include <cmath>
#include <cstdint>
#include <type_traits>
#include "core/hook.h"
#include "core/original.h"
#if !defined(__x86_64__)
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::math {
Calculation fDeterminant(const void* rows);;
using fDeterminantFn = Calculation(const void* rows);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// fInvertMatrix, zBWare.obj.

// 0x0045e610 -- the inverse of a four by four matrix, written out as sixteen
// cofactors over the determinant. cdecl, bare ret, two arguments: the answer
// first and the matrix second.
//
// The determinant is not computed here. The body hands the matrix to
// 0x0045e4d0 and divides one by what comes back, and that reciprocal is the
// only thing kept across the sixteen blocks that follow. There is no test of
// it: a singular matrix divides by zero and the answer is filled with
// infinities, exactly as the original leaves it.
//
// The sixteen blocks are all one shape -- six triple products of matrix
// elements, added and subtracted in a fixed order, multiplied by the
// reciprocal and rounded once on the way to memory. Each is the cofactor of
// the transposed position, which is why the row and column of an entry are
// the ones missing from its products.
//
// The six products and their additions retain the selected arithmetic width
// until each output store. The native entry selects ordinary float after
// device startup (PC24) and double for the startup PC53 environment. The
// comparison entry uses the original coprocessor control word. Association
// remains strictly left to right, matching the original block order.
//
// The determinant has a wide result ABI; its implementation uses the same
// precision selection, and no extra binary32 store is inserted before the
// reciprocal on the PC53 path.
//
// The blocks read the matrix afresh for every factor and write the answer as
// they go, so an in-place call -- the same array as both arguments -- would
// see the first entries it wrote in the products of the later ones. The
// original is written that way and this is too.

namespace nfs::math {
namespace {

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template<class Real>
inline Real Wide(float value) {
    return static_cast<Real>(value);
}

// The determinant, answered on the coprocessor stack and never rounded.
using DeterminantFn = Calculation(const float* matrix);

}  // namespace

void fInvertMatrix(float* destination, const float* source) {
    WithPrecision([&]<class Real> {
#if defined(__x86_64__)
    if constexpr (std::is_same_v<Real, float>) {
        // Tiny/large matrices can have a representable inverse while their
        // cofactor products or reciprocal exceed binary32's exponent range.
        // Condition that span, or use the ordinary binary64 formula.
        bool wideExponent = false;
        for (unsigned i = 0; i != 16; ++i) {
            const float magnitude = std::fabs(source[i]);
            if (std::isfinite(magnitude) && magnitude != 0 &&
                (magnitude < 0x1p-30f || magnitude > 0x1p30f)) wideExponent = true;
        }
        if (wideExponent) {
            int low = 1024;
            int high = -1024;
            bool finite = true;
            for (unsigned i = 0; i != 16; ++i) {
                if (!std::isfinite(source[i])) finite = false;
                else if (source[i] != 0) {
                    const int exponent = std::ilogb(source[i]);
                    if (exponent < low) low = exponent;
                    if (exponent > high) high = exponent;
                }
            }
            const auto from = reinterpret_cast<std::uintptr_t>(source);
            const auto to = reinterpret_cast<std::uintptr_t>(destination);
            const bool overlaps = from < to + 64 && to < from + 64;
            if (finite && high - low < 24 && !overlaps) {
                // Power-of-two conditioning keeps the PC24 operation graph
                // and mantissas while moving uniform scales into float range.
                float scaled[16];
                float inverse[16];
                for (unsigned i = 0; i != 16; ++i) scaled[i] = ::nfs::math::NativeScalbn(source[i], -high);
                fInvertMatrix(inverse, scaled);
                for (unsigned i = 0; i != 16; ++i)
                    destination[i] = static_cast<float>(::nfs::math::NativeScalbn(double(inverse[i]), -high));
                return;
            }
            const auto held = ::nfs::platform::CurrentPrecision();
            struct Restore {
                ::nfs::platform::NativeFpPrecision precision;
                ~Restore() { ::nfs::platform::SetPrecision(precision); }
            } restore{held};
            ::nfs::platform::SetPrecision(::nfs::platform::NativeFpPrecision::Double);
            fInvertMatrix(destination, source);
            return;
        }
    }
#endif
    const Real determinant =
        ::nfs::Named<::nfs::math::fDeterminantFn>(&::nfs::math::fDeterminant)(source);
#if defined(__x86_64__)
    const Real inverse = Real(1.0) / determinant; // Unity at 0x0089096c.
#else
    const Real inverse = Global<const float>(NFS_AT(sharedUnitAndBaseInterface)) / determinant;
#endif

    destination[0] = static_cast<float>(
        (Wide<Real>(source[11]) * source[13] * source[6]
         - Wide<Real>(source[13]) * source[10] * source[7]
         + Wide<Real>(source[9]) * source[14] * source[7]
         - Wide<Real>(source[5]) * source[11] * source[14]
         - Wide<Real>(source[9]) * source[15] * source[6]
         + Wide<Real>(source[5]) * source[15] * source[10]
        ) * inverse);
    destination[1] = static_cast<float>(
        (Wide<Real>(source[13]) * source[10] * source[3]
         - Wide<Real>(source[11]) * source[13] * source[2]
         - Wide<Real>(source[9]) * source[14] * source[3]
         + Wide<Real>(source[9]) * source[15] * source[2]
         + Wide<Real>(source[11]) * source[14] * source[1]
         - Wide<Real>(source[1]) * source[15] * source[10]
        ) * inverse);
    destination[2] = static_cast<float>(
        (Wide<Real>(source[13]) * source[7] * source[2]
         - Wide<Real>(source[13]) * source[6] * source[3]
         + Wide<Real>(source[5]) * source[14] * source[3]
         - Wide<Real>(source[14]) * source[1] * source[7]
         - Wide<Real>(source[5]) * source[15] * source[2]
         + Wide<Real>(source[1]) * source[15] * source[6]
        ) * inverse);
    destination[3] = static_cast<float>(
        (Wide<Real>(source[9]) * source[6] * source[3]
         - Wide<Real>(source[9]) * source[7] * source[2]
         - Wide<Real>(source[5]) * source[10] * source[3]
         + Wide<Real>(source[5]) * source[11] * source[2]
         + Wide<Real>(source[1]) * source[10] * source[7]
         - Wide<Real>(source[11]) * source[1] * source[6]
        ) * inverse);
    destination[4] = static_cast<float>(
        (Wide<Real>(source[12]) * source[10] * source[7]
         - Wide<Real>(source[12]) * source[11] * source[6]
         - Wide<Real>(source[8]) * source[14] * source[7]
         + Wide<Real>(source[4]) * source[11] * source[14]
         + Wide<Real>(source[8]) * source[15] * source[6]
         - Wide<Real>(source[4]) * source[15] * source[10]
        ) * inverse);
    destination[5] = static_cast<float>(
        (Wide<Real>(source[12]) * source[11] * source[2]
         - Wide<Real>(source[12]) * source[10] * source[3]
         + Wide<Real>(source[8]) * source[14] * source[3]
         - Wide<Real>(source[11]) * source[14] * source[0]
         - Wide<Real>(source[8]) * source[15] * source[2]
         + Wide<Real>(source[0]) * source[15] * source[10]
        ) * inverse);
    destination[6] = static_cast<float>(
        (Wide<Real>(source[12]) * source[6] * source[3]
         - Wide<Real>(source[12]) * source[7] * source[2]
         - Wide<Real>(source[4]) * source[14] * source[3]
         + Wide<Real>(source[4]) * source[15] * source[2]
         + Wide<Real>(source[14]) * source[0] * source[7]
         - Wide<Real>(source[0]) * source[15] * source[6]
        ) * inverse);
    destination[7] = static_cast<float>(
        (Wide<Real>(source[8]) * source[7] * source[2]
         - Wide<Real>(source[8]) * source[6] * source[3]
         + Wide<Real>(source[4]) * source[10] * source[3]
         - Wide<Real>(source[0]) * source[10] * source[7]
         - Wide<Real>(source[4]) * source[11] * source[2]
         + Wide<Real>(source[11]) * source[0] * source[6]
        ) * inverse);
    destination[8] = static_cast<float>(
        (Wide<Real>(source[5]) * source[12] * source[11]
         - Wide<Real>(source[12]) * source[9] * source[7]
         + Wide<Real>(source[8]) * source[13] * source[7]
         - Wide<Real>(source[4]) * source[11] * source[13]
         - Wide<Real>(source[5]) * source[8] * source[15]
         + Wide<Real>(source[4]) * source[9] * source[15]
        ) * inverse);
    destination[9] = static_cast<float>(
        (Wide<Real>(source[12]) * source[9] * source[3]
         - Wide<Real>(source[12]) * source[11] * source[1]
         - Wide<Real>(source[8]) * source[13] * source[3]
         + Wide<Real>(source[11]) * source[13] * source[0]
         + Wide<Real>(source[8]) * source[1] * source[15]
         - Wide<Real>(source[9]) * source[0] * source[15]
        ) * inverse);
    destination[10] = static_cast<float>(
        (Wide<Real>(source[12]) * source[1] * source[7]
         - Wide<Real>(source[5]) * source[12] * source[3]
         + Wide<Real>(source[4]) * source[13] * source[3]
         - Wide<Real>(source[13]) * source[0] * source[7]
         - Wide<Real>(source[4]) * source[1] * source[15]
         + Wide<Real>(source[5]) * source[0] * source[15]
        ) * inverse);
    destination[11] = static_cast<float>(
        (Wide<Real>(source[5]) * source[8] * source[3]
         - Wide<Real>(source[8]) * source[1] * source[7]
         - Wide<Real>(source[4]) * source[9] * source[3]
         + Wide<Real>(source[9]) * source[0] * source[7]
         + Wide<Real>(source[4]) * source[11] * source[1]
         - Wide<Real>(source[5]) * source[11] * source[0]
        ) * inverse);
    destination[12] = static_cast<float>(
        (Wide<Real>(source[12]) * source[9] * source[6]
         - Wide<Real>(source[5]) * source[12] * source[10]
         - Wide<Real>(source[8]) * source[13] * source[6]
         + Wide<Real>(source[5]) * source[8] * source[14]
         + Wide<Real>(source[4]) * source[13] * source[10]
         - Wide<Real>(source[4]) * source[9] * source[14]
        ) * inverse);
    destination[13] = static_cast<float>(
        (Wide<Real>(source[12]) * source[1] * source[10]
         - Wide<Real>(source[12]) * source[9] * source[2]
         + Wide<Real>(source[8]) * source[13] * source[2]
         - Wide<Real>(source[13]) * source[0] * source[10]
         - Wide<Real>(source[8]) * source[14] * source[1]
         + Wide<Real>(source[9]) * source[14] * source[0]
        ) * inverse);
    destination[14] = static_cast<float>(
        (Wide<Real>(source[5]) * source[12] * source[2]
         - Wide<Real>(source[12]) * source[1] * source[6]
         - Wide<Real>(source[4]) * source[13] * source[2]
         + Wide<Real>(source[13]) * source[0] * source[6]
         + Wide<Real>(source[4]) * source[14] * source[1]
         - Wide<Real>(source[5]) * source[14] * source[0]
        ) * inverse);
    destination[15] = static_cast<float>(
        (Wide<Real>(source[8]) * source[1] * source[6]
         - Wide<Real>(source[5]) * source[8] * source[2]
         + Wide<Real>(source[4]) * source[9] * source[2]
         - Wide<Real>(source[9]) * source[0] * source[6]
         - Wide<Real>(source[4]) * source[1] * source[10]
         + Wide<Real>(source[5]) * source[0] * source[10]
        ) * inverse);
    });
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0045e610, nfs::math::fInvertMatrix);
NFS_DIAGNOSTIC_CODE(0x0045e610, nfs::math::fInvertMatrix);
