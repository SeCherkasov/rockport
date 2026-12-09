#if defined(__x86_64__)
#include "game/math/calculation.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
namespace nfs::math { int ArcSine_45dd10(float); }
namespace nfs::math {
namespace {


inline Calculation Wide(float value) { return value; }

}  // namespace

// 0x0045D900, 19 bytes. 0x7FFFFFFF over the argument, doubled (`shl
// eax,1`), or 0x7FFFFFFF itself when the argument is zero. zBWare.obj.
// Cdecl, `ret`.
int Reciprocal_45d900(int value) {
    if (value == 0) {
        return 0x7fffffff;
    }
    const int quotient = 0x7fffffff / value;
    return static_cast<int>(static_cast<unsigned>(quotient) << 1);
}

// 0x0045DD10 -- arc sine of a float as a binary angle in eax (0x4000 a
// right angle). Cdecl, one word, `ret` (math/slerp.cpp). The float is
// handed on as the word it is (`mov eax,[esp+4]; push eax`), not through
// the coprocessor, so both sides take its bits.
using ArcSine4623c0Fn = int(unsigned bits);

// 0x004623C0, 24 bytes. Arc cosine as a binary angle: 0x4000 less the arc
// sine of 0x0045DD10, answered in ax (`mov ax,cx`). zBWare.obj. Cdecl,
// `ret`.
unsigned short ArcCosine_4623c0(unsigned bits) {
    const int arc = ArcSine_45dd10(std::bit_cast<float>(bits));
    return static_cast<unsigned short>(0x4000 - arc);
}

// 0x005C7250, 43 bytes. The cross product of b - a and c - a in the plane,
// (c.y - a.y) * (b.x - a.x) - (b.y - a.y) * (c.x - a.x), all at register
// width, and tail-jumped into _ftol (0x007C4B80), whose edx:eax goes back.
// zFoundation.obj. Cdecl, `ret` (the one in _ftol).
long long Cross_5c7250(const float* a, const float* b, const float* c) {
    return WithPrecision([&]<class Real>() -> long long {
    const Real left = (Real(c[1]) - a[1]) * (Real(b[0]) - a[0]);
    const Real right = (Real(b[1]) - a[1]) * (Real(c[0]) - a[0]);
    return ::nfs::math::IntegerConversion::ToInt64(left - right);
    });
}

// 0x00648EF0, 9 bytes. The product of the two floats, left wide. Cdecl,
// `ret`.
Calculation Multiply_648ef0(float left, float right) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return Real(left) * right;
    });
}

// 0x00648F00, 9 bytes. The first float over the second, left wide. Cdecl,
// `ret`.
Calculation Divide_648f00(float left, float right) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return Real(left) / right;
    });
}

// 0x00667740, 15 bytes. The product of the two floats times the float at
// 0x008A9390 (1.9040366e-4), left wide. Cdecl, `ret`.
Calculation ScaledProduct_667740(float left, float right) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return Real(left) * right * 0.00019040366f;
    });
}

}  // namespace nfs::math


#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// Scalar arithmetic leaves that nothing in the image calls or lists in a
// table. Each is placed here by its content alone: products, quotients, a
// fixed-point reciprocal, an arc cosine in binary-angle units and a
// truncated two-dimensional cross product.

namespace nfs::math {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline long double Wide(float value) { return value; }

}  // namespace

// 0x0045D900, 19 bytes. 0x7FFFFFFF over the argument, doubled (`shl
// eax,1`), or 0x7FFFFFFF itself when the argument is zero. zBWare.obj.
// Cdecl, `ret`.
int Reciprocal_45d900(int value) {
    if (value == 0) {
        return 0x7fffffff;
    }
    const int quotient = 0x7fffffff / value;
    return static_cast<int>(static_cast<unsigned>(quotient) << 1);
}

// 0x0045DD10 -- arc sine of a float as a binary angle in eax (0x4000 a
// right angle). Cdecl, one word, `ret` (math/slerp.cpp). The float is
// handed on as the word it is (`mov eax,[esp+4]; push eax`), not through
// the coprocessor, so both sides take its bits.
using ArcSine4623c0Fn = int(unsigned bits);

// 0x004623C0, 24 bytes. Arc cosine as a binary angle: 0x4000 less the arc
// sine of 0x0045DD10, answered in ax (`mov ax,cx`). zBWare.obj. Cdecl,
// `ret`.
unsigned short ArcCosine_4623c0(unsigned bits) {
    const int arc = ::nfs::CodeAt<ArcSine4623c0Fn>(0x0045dd10u)(bits);
    return static_cast<unsigned short>(0x4000 - arc);
}

// 0x005C7250, 43 bytes. The cross product of b - a and c - a in the plane,
// (c.y - a.y) * (b.x - a.x) - (b.y - a.y) * (c.x - a.x), all at register
// width, and tail-jumped into _ftol (0x007C4B80), whose edx:eax goes back.
// zFoundation.obj. Cdecl, `ret` (the one in _ftol).
long long Cross_5c7250(const float* a, const float* b, const float* c) {
    const long double left = (Wide(c[1]) - a[1]) * (Wide(b[0]) - a[0]);
    const long double right = (Wide(b[1]) - a[1]) * (Wide(c[0]) - a[0]);
    return ::nfs::math::IntegerConversion::ToInt64(left - right);
}

// 0x00648EF0, 9 bytes. The product of the two floats, left wide. Cdecl,
// `ret`.
long double Multiply_648ef0(float left, float right) {
    return Wide(left) * right;
}

// 0x00648F00, 9 bytes. The first float over the second, left wide. Cdecl,
// `ret`.
long double Divide_648f00(float left, float right) {
    return Wide(left) / right;
}

// 0x00667740, 15 bytes. The product of the two floats times the float at
// 0x008A9390 (1.9040366e-4), left wide. Cdecl, `ret`.
long double ScaledProduct_667740(float left, float right) {
    return Wide(left) * right * Global<const float>(NFS_AT(sharedFloat0p00019040366));
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0045d900, nfs::math::Reciprocal_45d900);
NFS_DIAGNOSTIC_CODE(0x0045d900, nfs::math::Reciprocal_45d900);
NFS_BIND_CODE(0x004623c0, nfs::math::ArcCosine_4623c0);
NFS_DIAGNOSTIC_CODE(0x004623c0, nfs::math::ArcCosine_4623c0);
NFS_BIND_CODE(0x005c7250, nfs::math::Cross_5c7250);
NFS_DIAGNOSTIC_CODE(0x005c7250, nfs::math::Cross_5c7250);
NFS_BIND_CODE(0x00648ef0, nfs::math::Multiply_648ef0);
NFS_DIAGNOSTIC_CODE(0x00648ef0, nfs::math::Multiply_648ef0);
NFS_BIND_CODE(0x00648f00, nfs::math::Divide_648f00);
NFS_DIAGNOSTIC_CODE(0x00648f00, nfs::math::Divide_648f00);
NFS_BIND_CODE(0x00667740, nfs::math::ScaledProduct_667740);
NFS_DIAGNOSTIC_CODE(0x00667740, nfs::math::ScaledProduct_667740);

#endif
