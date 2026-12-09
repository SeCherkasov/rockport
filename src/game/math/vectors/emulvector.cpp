#if defined(__x86_64__)
#include "game/math/vectors/vector_transform.h"
#include "game/math/scalar/sine.h"
#include "game/math/calculation.h"
#include "platform/render/math.h"
#include <cstring>

namespace nfs::math {
namespace {
void Identity(float* result) {
    for (unsigned i = 0; i < 16; ++i) result[i] = i % 5 == 0 ? 1.0f : 0.0f;
}
float Rounded(double value) { volatile float result = static_cast<float>(value); return result; }
}

void AxisAngleToAffine_6bd980(void* out, const void* axis, unsigned angle) {
    WithPrecision([&]<class Real>() {
    auto* result = static_cast<float*>(out);
    const auto* v = static_cast<const float*>(axis);
    const float c = Rounded(CosineOfPackedAngle(angle));
    const Real s = Real(SineOfPackedAngle(static_cast<unsigned short>(angle)));
    const Real t = Real(1) - c;
    const Real x = v[0], y = v[1];
    const float z = v[2];
    const Real xt = x * t;
    const float yt = Rounded(y * t);
    Identity(result);
    result[0] = Rounded(xt * x + c);
    const Real xy = xt * y;
    const Real zs = Real(z) * s;
    result[1] = Rounded(xy - zs);
    const float xz = Rounded(xt * z);
    const Real ys = y * s;
    const float ysStored = Rounded(ys);
    result[2] = Rounded(ys + xz);
    result[4] = Rounded(zs + xy);
    result[5] = Rounded(Real(yt) * y + c);
    const Real yz = Real(yt) * z;
    const Real xs = x * s;
    result[6] = Rounded(yz - xs);
    result[8] = Rounded(Real(xz) - ysStored);
    result[9] = Rounded(xs + yz);
    result[10] = Rounded((Real(z) * z) * t + c);
    });
}

void* MultiplyByTranslation_6bdd50(void* result, const void* source, const void* place) {
    float translation[16]; Identity(translation);
    std::memcpy(translation + 12, place, 3 * sizeof(float));
    return platform::render::MatrixMultiply(result, source, translation);
}
void* eCreateRotationZ(float* result, unsigned angle) {
    return WithPrecision([&]<class Real>() -> void* {
    const float c = Rounded(CosineOfPackedAngle(angle));
    const Real s = Real(SineOfPackedAngle(static_cast<unsigned short>(angle)));
    Identity(result);
    result[0] = result[5] = c;
    result[1] = Rounded(s); result[4] = Rounded(-s);
    return result;
    });
}
void* eRotateX(void* result, const void* source, unsigned angle) {
    return WithPrecision([&]<class Real>() -> void* {
    const float c = Rounded(CosineOfPackedAngle(angle));
    const Real s = Real(SineOfPackedAngle(static_cast<unsigned short>(angle)));
    float rotation[16]; Identity(rotation);
    rotation[5] = rotation[10] = c;
    rotation[6] = Rounded(s); rotation[9] = Rounded(-s);
    return platform::render::MatrixMultiply(result, source, rotation);
    });
}
void* eRotateY(void* result, const void* source, unsigned angle) {
    return WithPrecision([&]<class Real>() -> void* {
    const float c = Rounded(CosineOfPackedAngle(angle));
    const Real s = Real(SineOfPackedAngle(static_cast<unsigned short>(angle)));
    float rotation[16]; Identity(rotation);
    rotation[0] = rotation[10] = c;
    rotation[2] = Rounded(-s); rotation[8] = Rounded(s);
    return platform::render::MatrixMultiply(result, source, rotation);
    });
}
void* eRotateZ(void* result, const void* source, unsigned angle) {
    float rotation[16]; eCreateRotationZ(rotation, angle);
    return platform::render::MatrixMultiply(result, source, rotation);
}
void* eMulVector(void* result, const void* matrix, const void* vector) {
    return platform::render::Vec4Transform(result, vector, matrix);
}
void* eMulVector3(void* result, const void* matrix, const void* vector) {
    return platform::render::Vec3Transform(result, vector, matrix);
}
void TransformVector3PhysicalReply(void* result, const void* matrix, const void* vector) {
    eMulVector3(result, matrix, vector);
}
void* eInvertRotationMatrix(void* result, const void* source) {
    platform::render::MatrixTranspose(result, source);
    auto* matrix = static_cast<float*>(result);
    matrix[3] = matrix[7] = matrix[11] = matrix[15] = 0;
    matrix[12] = matrix[13] = matrix[14] = 0;
    return result;
}
} // namespace nfs::math
#else
#include "game/math/vectors/vector_transform.h"

#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/scalar/sine.h"
#include "game/math/matrices/matrix.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep06 {
void* Relay_45ed30(void* out, const void* in);;
using Relay_45ed30Fn = void*(void* out, const void* in);;
}  // namespace nfs::sweep06

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep06 {
}  // namespace nfs::sweep06




namespace nfs::math {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// The x87 keeps everything at stack width until a store rounds it; long double
// is the only C++ type that says so on this target.
inline long double Wide(float value) { return value; }

// D3DXMatrixMultiply(out, left, right) and D3DXVec4Transform(out, vector,
// matrix), reached through the image's own thunks so that the call goes where
// the original's went.
using MatrixMultiplyFn = void* NFS_STDCALL(void*, const void*, const void*);
using Vec4TransformFn = void* NFS_STDCALL(void*, const void*, const void*);

constexpr unsigned kMatrixMultiply = 0x007e7d5eu;
constexpr unsigned kVec4Transform = 0x007e7d64u;

// The identity as sixteen words, written out rather than looped: at -O3 any
// loop over this turns into a memset, and the original makes no call there.
void WriteIdentity(void* matrix) {
    At<unsigned>(matrix, 0x00) = 0x3f800000u;
    At<unsigned>(matrix, 0x04) = 0u;
    At<unsigned>(matrix, 0x08) = 0u;
    At<unsigned>(matrix, 0x0c) = 0u;
    At<unsigned>(matrix, 0x10) = 0u;
    At<unsigned>(matrix, 0x14) = 0x3f800000u;
    At<unsigned>(matrix, 0x18) = 0u;
    At<unsigned>(matrix, 0x1c) = 0u;
    At<unsigned>(matrix, 0x20) = 0u;
    At<unsigned>(matrix, 0x24) = 0u;
    At<unsigned>(matrix, 0x28) = 0x3f800000u;
    At<unsigned>(matrix, 0x2c) = 0u;
    At<unsigned>(matrix, 0x30) = 0u;
    At<unsigned>(matrix, 0x34) = 0u;
    At<unsigned>(matrix, 0x38) = 0u;
    At<unsigned>(matrix, 0x3c) = 0x3f800000u;
}

// kVec4Transform ---

// 0x0045DBF0 and 0x0045DB30: cosine and sine of the low half of a word, both
// answering wide. Cosine is stored once; sine stays wide through the
// original independent stores and sign changes. Preserve the full incoming
// DWORD when forwarding it to the packed-angle bodies.
using CosineFn = long double(unsigned);
using SineFn = long double(unsigned);

constexpr unsigned kCosine = 0x0045dbf0u;
constexpr unsigned kSine = 0x0045db30u;

// 0x006BDB50, called by address from eRotateZ.
constexpr unsigned kCreateRotationZ = 0x006bdb50u;

// D3DXVec3Transform, the third d3dx9 import here: WINAPI, and the vector it
// writes is a D3DXVECTOR4 whatever its caller named it.
using Vec3TransformFn = void* NFS_STDCALL(void*, const void*, const void*);

constexpr unsigned kVec3Transform = 0x007e7d6au;

// 0x0045ED30: cdecl, destination first; the transpose of a four-by-four.
using TransposeFn = void* (void*, const void*);

}  // namespace

// 0x006BD980. Rotation by a packed angle about a unit axis, spread into a
// four-by-four. The angle arrives as a whole DWORD; the packed-angle
// bodies select its low half after receiving the unchanged word.
void AxisAngleToAffine_6bd980(void* result, const void* axis, unsigned angle) {
    void* const destination = result;
    const void* const originalAxis = axis;
    unsigned cosineWord;
    asm volatile("fstps %[word]"
                 : [word] "=m"(cosineWord)
                 : "t"(::nfs::CodeAt<CosineFn>(kCosine)(angle))
                 : "st", "memory");
    unsigned alongYWord, ysWord;
    void* eaxReply;
    // Original float spills and the two incoming parameter-word writes
    // must stay in this order while sine and the cross terms remain wide.
    asm volatile(
        "flds %[one]\n\t"
        "fsubs %[cosine]\n\t"
        "flds 0(%[axis])\n\t"
        "flds 4(%[axis])\n\t"
        "movl 8(%[axis]), %%eax\n\t"
        "fld %%st(1)\n\t"
        "movl %%eax, %[axisWord]\n\t"
        "fmul %%st(3), %%st\n\t"
        "fld %%st(1)\n\t"
        "xorl %%ecx, %%ecx\n\t"
        "fmul %%st(4), %%st\n\t"
        "movl %%ecx, 12(%[out])\n\t"
        "movl %%ecx, 28(%[out])\n\t"
        "movl %%ecx, 44(%[out])\n\t"
        "fstps %[alongY]\n\t"
        "movl %%ecx, 48(%[out])\n\t"
        "movl %%ecx, 52(%[out])\n\t"
        "fld %%st(0)\n\t"
        "movl %%ecx, 56(%[out])\n\t"
        "fmul %%st(3), %%st\n\t"
        "movl $0x3f800000, 60(%[out])\n\t"
        "fadds %[cosine]\n\t"
        "fstps 0(%[out])\n\t"
        "fld %%st(0)\n\t"
        "fmul %%st(2), %%st\n\t"
        "flds %[axisWord]\n\t"
        "fmul %%st(6), %%st\n\t"
        "fld %%st(1)\n\t"
        "fsub %%st(1), %%st\n\t"
        "fstps 4(%[out])\n\t"
        "fxch %%st(2)\n\t"
        "fmuls %[axisWord]\n\t"
        "fstps %[resultWord]\n\t"
        "fld %%st(2)\n\t"
        "fmul %%st(6), %%st\n\t"
        "fsts %[ys]\n\t"
        "fadds %[resultWord]\n\t"
        "fstps 8(%[out])\n\t"
        "fxch %%st(1)\n\t"
        "fadd %%st(1), %%st\n\t"
        "fstps 16(%[out])\n\t"
        "fstp %%st(0)\n\t"
        "flds %[alongY]\n\t"
        "fmul %%st(1), %%st\n\t"
        "fadds %[cosine]\n\t"
        "fstps 20(%[out])\n\t"
        "fstp %%st(0)\n\t"
        "flds %[alongY]\n\t"
        "fmuls %[axisWord]\n\t"
        "fxch %%st(1)\n\t"
        "fmul %%st(3), %%st\n\t"
        "fld %%st(1)\n\t"
        "fsub %%st(1), %%st\n\t"
        "fstps 24(%[out])\n\t"
        "flds %[resultWord]\n\t"
        "fsubs %[ys]\n\t"
        "fstps 32(%[out])\n\t"
        "fadd %%st(1), %%st\n\t"
        "fstps 36(%[out])\n\t"
        "fstp %%st(0)\n\t"
        "flds %[axisWord]\n\t"
        "fmuls %[axisWord]\n\t"
        "fmul %%st(1), %%st\n\t"
        "fadds %[cosine]\n\t"
        "fstps 40(%[out])\n\t"
        "fstp %%st(0)\n\t"
        "fstp %%st(0)\n\t"
        "movl %[out], %%eax"
        : "=&a"(eaxReply), [axisWord] "+m"(axis), [resultWord] "+m"(result),
          [alongY] "=m"(alongYWord), [ys] "=m"(ysWord)
        : "t"(::nfs::CodeAt<SineFn>(kSine)(angle)), [axis] "r"(originalAxis),
          [out] "r"(destination), [cosine] "m"(cosineWord),
          [one] "m"(*reinterpret_cast<const float*>(NFS_AT_INT(sharedUnitAndBaseInterface)))
        : "ecx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
}

// 0x006BDD50. `result = source * translate(place)`. The translation is built
// as a whole identity on the stack because that is what D3DXMatrixMultiply
// reads; the answer of the import -- the destination pointer -- is left in eax
// and this returns it unchanged.
void* MultiplyByTranslation_6bdd50(void* result, const void* source,
                                   const void* place) {
    alignas(16) unsigned char translation[0x40];
    WriteIdentity(translation);
    At<unsigned>(translation, 0x30) = At<unsigned>(place, 0x00);
    At<unsigned>(translation, 0x34) = At<unsigned>(place, 0x04);
    At<unsigned>(translation, 0x38) = At<unsigned>(place, 0x08);
    return ::nfs::CodeAt<MatrixMultiplyFn>(kMatrixMultiply)(
        result, source, translation);
}

// 0x006BDB50. The rotation about Z by a packed angle, written straight into
// the caller's matrix. The original leaves the destination in eax, and so do
// we.
void* eCreateRotationZ(float* result, unsigned angle) {
    unsigned cosineWord;
    asm volatile("fstps %[word]"
                 : [word] "=m"(cosineWord)
                 : "t"(::nfs::CodeAt<CosineFn>(kCosine)(angle))
                 : "st", "memory");
    // Store each sign from the original wide reply under the caller's RC.
    asm volatile("flds %[cosine]\n\t"
                 "movl %[out], %%eax\n\t"
                 "movl %[cosine], %%edx\n\t"
                 "fstps 0(%%eax)\n\t"
                 "xorl %%ecx, %%ecx\n\t"
                 "fsts 4(%%eax)\n\t"
                 "movl %%edx, 20(%%eax)\n\t"
                 "fchs\n\t"
                 "movl $0x3f800000, %%edx\n\t"
                 "fstps 16(%%eax)"
                 :
                 : "t"(::nfs::CodeAt<SineFn>(kSine)(angle)), [out] "r"(result),
                   [cosine] "m"(cosineWord)
                 : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)");
    At<unsigned>(result, 0x08) = 0u;
    At<unsigned>(result, 0x0c) = 0u;
    At<unsigned>(result, 0x18) = 0u;
    At<unsigned>(result, 0x1c) = 0u;
    At<unsigned>(result, 0x20) = 0u;
    At<unsigned>(result, 0x24) = 0u;
    At<unsigned>(result, 0x28) = 0x3f800000u;
    At<unsigned>(result, 0x2c) = 0u;
    At<unsigned>(result, 0x30) = 0u;
    At<unsigned>(result, 0x34) = 0u;
    At<unsigned>(result, 0x38) = 0u;
    At<unsigned>(result, 0x3c) = 0x3f800000u;
    return result;
}

// 0x006BDBB0. `result = source * X(angle)`. The rotation is built in a frame
// the original aligns to sixteen and handed to D3DXMatrixMultiply as the
// right operand; the answer is the import's, which is the destination.
void* eRotateX(void* result, const void* source, unsigned angle) {
    unsigned cosineWord;
    asm volatile("fstps %[word]"
                 : [word] "=m"(cosineWord)
                 : "t"(::nfs::CodeAt<CosineFn>(kCosine)(angle))
                 : "st", "memory");
    alignas(16) unsigned rotation[16];
    asm volatile("fsts 24(%[out])\n\t"
                 "movl %[cosine], %%eax\n\t"
                 "fchs\n\t"
                 "fstps 36(%[out])\n\t"
                 "movl %%eax, 20(%[out])\n\t"
                 "movl %%eax, 40(%[out])"
                 :
                 : "t"(::nfs::CodeAt<SineFn>(kSine)(angle)), [out] "r"(rotation),
                   [cosine] "m"(cosineWord)
                 : "eax", "memory", "st");
    rotation[0] = 0x3f800000u;
    rotation[1] = 0u;
    rotation[2] = 0u;
    rotation[3] = 0u;
    rotation[4] = 0u;
    rotation[7] = 0u;
    rotation[8] = 0u;
    rotation[11] = 0u;
    rotation[12] = 0u;
    rotation[13] = 0u;
    rotation[14] = 0u;
    rotation[15] = 0x3f800000u;
    return ::nfs::CodeAt<MatrixMultiplyFn>(kMatrixMultiply)(result, source,
                                                           rotation);
}

// 0x006BDC60. `result = source * Y(angle)`, the same shape with the sine in
// the corners of the first and third rows.
void* eRotateY(void* result, const void* source, unsigned angle) {
    unsigned cosineWord;
    asm volatile("fstps %[word]"
                 : [word] "=m"(cosineWord)
                 : "t"(::nfs::CodeAt<CosineFn>(kCosine)(angle))
                 : "st", "memory");
    alignas(16) unsigned rotation[16];
    asm volatile("fld %%st(0)\n\t"
                 "movl %[cosine], %%eax\n\t"
                 "fchs\n\t"
                 "fstps 8(%[out])\n\t"
                 "fstps 32(%[out])\n\t"
                 "movl %%eax, 0(%[out])\n\t"
                 "movl %%eax, 40(%[out])"
                 :
                 : "t"(::nfs::CodeAt<SineFn>(kSine)(angle)), [out] "r"(rotation),
                   [cosine] "m"(cosineWord)
                 : "eax", "memory", "st", "st(1)");
    rotation[1] = 0u;
    rotation[3] = 0u;
    rotation[4] = 0u;
    rotation[5] = 0x3f800000u;
    rotation[6] = 0u;
    rotation[7] = 0u;
    rotation[9] = 0u;
    rotation[11] = 0u;
    rotation[12] = 0u;
    rotation[13] = 0u;
    rotation[14] = 0u;
    rotation[15] = 0x3f800000u;
    return ::nfs::CodeAt<MatrixMultiplyFn>(kMatrixMultiply)(result, source,
                                                           rotation);
}

// 0x006BDD20. `result = source * Z(angle)`; unlike its two siblings it lets
// eCreateRotationZ build the rotation, and calls it by address.
void* eRotateZ(void* result, const void* source, unsigned angle) {
    alignas(16) float rotation[16];
    ::nfs::CodeAt<CreateRotationZFn>(kCreateRotationZ)(rotation, angle);
    return ::nfs::CodeAt<MatrixMultiplyFn>(kMatrixMultiply)(result, source,
                                                           rotation);
}

// 0x006BD920. A vector through a matrix by D3DXVec4Transform. The wrapper
// takes the matrix before the vector and the import the other way round, so
// the two swap on the way through.
void* eMulVector(void* result, const void* matrix, const void* vector) {
    return ::nfs::CodeAt<Vec4TransformFn>(kVec4Transform)(result, vector,
                                                         matrix);
}

// 0x006BD940. The same swap in front of D3DXVec3Transform; sixteen bytes land
// at the destination, the fourth being the w the import computes.
void* eMulVector3(void* result, const void* matrix, const void* vector) {
    return ::nfs::CodeAt<Vec3TransformFn>(kVec3Transform)(result, vector,
                                                         matrix);
}

// Camera assembly can consume the physical EAX/ECX/EDX reply of this entry.
// Keep the original wrapper call shape; in the Linux build its realignment
// epilogue restores ECX to the caller's first argument slot.
void TransformVector3PhysicalReply(void* result, const void* matrix,
                                  const void* vector) {
    ::nfs::CodeAt<void(void*, const void*, const void*)>(0x006bd940u)(
        result, matrix, vector);
}

// 0x006BE140. The transpose of the source, then the fourth column and the
// fourth row cleared -- the corner included, so the answer is not affine and
// the original means it that way: [+0x3C] is written zero with the rest.
void* eInvertRotationMatrix(void* result, const void* source) {
    ::nfs::Named<::nfs::sweep06::Relay_45ed30Fn>(&::nfs::sweep06::Relay_45ed30)(result, source);
    At<unsigned>(result, 0x0c) = 0u;
    At<unsigned>(result, 0x1c) = 0u;
    At<unsigned>(result, 0x2c) = 0u;
    At<unsigned>(result, 0x3c) = 0u;
    At<unsigned>(result, 0x30) = 0u;
    At<unsigned>(result, 0x34) = 0u;
    At<unsigned>(result, 0x38) = 0u;
    return result;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0045ed20, nfs::math::TransformVector3PhysicalReply);
NFS_DIAGNOSTIC_CODE(0x0045ed20, nfs::math::TransformVector3PhysicalReply);
NFS_BIND_CODE(0x006bd920, nfs::math::eMulVector);
NFS_DIAGNOSTIC_CODE(0x006bd920, nfs::math::eMulVector);
NFS_BIND_CODE(0x006bd940, nfs::math::eMulVector3);
NFS_DIAGNOSTIC_CODE(0x006bd940, nfs::math::eMulVector3);
NFS_BIND_CODE(0x006bd980, nfs::math::AxisAngleToAffine_6bd980);
NFS_DIAGNOSTIC_CODE(0x006bd980, nfs::math::AxisAngleToAffine_6bd980);
NFS_BIND_CODE(0x006bdb50, nfs::math::eCreateRotationZ);
NFS_DIAGNOSTIC_CODE(0x006bdb50, nfs::math::eCreateRotationZ);
NFS_BIND_CODE(0x006bdbb0, nfs::math::eRotateX);
NFS_DIAGNOSTIC_CODE(0x006bdbb0, nfs::math::eRotateX);
NFS_BIND_CODE(0x006bdc60, nfs::math::eRotateY);
NFS_DIAGNOSTIC_CODE(0x006bdc60, nfs::math::eRotateY);
NFS_BIND_CODE(0x006bdd20, nfs::math::eRotateZ);
NFS_DIAGNOSTIC_CODE(0x006bdd20, nfs::math::eRotateZ);
NFS_BIND_CODE(0x006bdd50, nfs::math::MultiplyByTranslation_6bdd50);
NFS_DIAGNOSTIC_CODE(0x006bdd50, nfs::math::MultiplyByTranslation_6bdd50);
NFS_BIND_CODE(0x006be140, nfs::math::eInvertRotationMatrix);
NFS_DIAGNOSTIC_CODE(0x006be140, nfs::math::eInvertRotationMatrix);
#endif
