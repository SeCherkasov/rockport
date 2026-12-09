#include "game/math/calculation.h"
#include "game/math/transforms/packed_rotation.h"
#if defined(__x86_64__)
#include "game/math/native_transcendentals.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/vectors/vector_operations.h"
#include "game/math/scalar/tableangle.h"
#else
#include "core/x87.h"
#include "game/math/original_data/objects.h"
#endif
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void EulerFromMatrix_5ce6d0(const float* matrix, float* first, float* second, float* third);
#if defined(__x86_64__)
// The i686 entry remains in attrib/legacy/container.cpp. This numerical
// consumer is part of the packed-quaternion chain, independent of that TU's
// unrelated record readers and i386 bridges.
void EulerFromMatrix_5ce6d0(const float* matrix, float* first, float* second,
                          float* third) {
    const float sine = -matrix[6];
    const float cosine = static_cast<float>(::nfs::SquareRoot(1.0f - sine * sine));
    float front;
    float side;
    float up;
    float ahead;
    if (cosine == 0.0f) {
        side = matrix[4];
        front = -matrix[5];
        up = 0.0f;
        ahead = 1.0f;
    } else {
        const float scale = 1.0f / cosine;
        front = scale * matrix[7];
        side = scale * matrix[8];
        up = scale * matrix[3];
        ahead = scale * matrix[0];
    }
    const auto wrap = [](nfs::math::Calculation turn) {
        return turn < 0.0f ? turn + 1.0f : turn;
    };
    *first = static_cast<float>(wrap(-::nfs::math::TableAngleScrubbed(front, side)));
    *second = static_cast<float>(wrap(-::nfs::math::TableAngleScrubbed(sine, cosine)));
    *third = static_cast<float>(wrap(-::nfs::math::TableAngleScrubbed(up, ahead)));
}
#endif
}  // namespace nfs::attrib
namespace nfs::frontend {
}  // namespace nfs::frontend
namespace nfs::math {
void NormaliseQuaternionInPlace(float* quaternion);
void QuaternionToColumns(const void* quaternion, void* result);
}  // namespace nfs::math



namespace nfs::math {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


float TurnRadians() {
#if defined(__x86_64__)
    return 6.2831855f; // 0x008a2f94.
#else
    return NFS_OBJ(rdata_008A2F94);
#endif
}
unsigned RotationMask() {
#if defined(__x86_64__)
    return packedRotationState.mask;
#else
    return Global<unsigned>(NFS_AT(data_008F5928));
#endif
}
float PackScale() {
#if defined(__x86_64__)
    return packedRotationState.packScale;
#else
    return NFS_OBJ(bss_0091DD50);
#endif
}
float UnpackScale() {
#if defined(__x86_64__)
    return packedRotationState.unpackScale;
#else
    return NFS_OBJ(bss_0091DD54, .field_00);
#endif
}
}  // namespace


// 0x005C6780, 110 bytes. Builds a 3x3 rotation from three turn counts:
// the first, times [0x8A2F94], gives a rotation about the first axis
// written into `out` (1 at +0x0, cosine at +0x10 and +0x20, sine at +0x14
// and its negation at +0x1C, the rest zero; sine and cosine each rounded
// once, `fstp`/`fst`), which is then spun by the second turns into a
// local 3x3 (0x5C6620) and back by the third into `out` (0x5C66D0).
// Cdecl, four arguments, bare `ret`.
void BuildRotation_5c6780(float first, float second, float third,
                          float* out) {
    WithPrecision([&]<class Real> {
    // The turns go on as words: the original pushes its own argument slots.
    const Real angle =
        static_cast<Real>(first) * TurnRadians();
    float spun[9];
    At<unsigned>(out, 0x4) = 0;
    At<unsigned>(out, 0x8) = 0;
    At<unsigned>(out, 0xc) = 0;
    At<unsigned>(out, 0x18) = 0;
    At<unsigned>(out, 0x0) = 0x3f800000u;
    volatile float sineSlot = static_cast<float>(Sine(angle));
    const float sine = sineSlot;
    volatile float cosineSlot = static_cast<float>(Cosine(angle));
    const float cosine = cosineSlot;
    out[5] = sine;
    out[4] = cosine;
    out[7] = -sine;
    out[8] = cosine;
#if defined(__x86_64__)
    SpinRowsAboutSecondAxis(out, second, spun);
    SpinRowsAboutThirdAxis(spun, third, out);
#else
    using SpinFn = void(const float*, unsigned, float*);
    ::nfs::CodeAt<SpinFn>(0x005c6620u)(out, __builtin_bit_cast(unsigned, second),
                                spun);
    ::nfs::CodeAt<SpinFn>(0x005c66d0u)(spun, __builtin_bit_cast(unsigned, third),
                                out);
#endif
    });
}

// Unsigned word through fild: the original adds 2^32 when the sign bit is
// set, which is exactly the unsigned value; then scales by the float at
// [0x0091DD54] and rounds with fstp.
template<class Real>
inline unsigned ScaleWord_5ce330(unsigned word) {
    const Real wide =
        static_cast<Real>(word) * UnpackScale();
    volatile float slot = static_cast<float>(wide);
    const float rounded = slot;
    return __builtin_bit_cast(unsigned, rounded);
}

// 0x5CE330, 141 bytes. Masks the three words of `packed` with
// [0x008F5928], turns each into an angle, builds a rotation into a local
// 3x3 matrix (0x5C6780) and converts it into the quaternion at `result`
// (0x5C60E0). cdecl, plain ret.
void Rotate_5ce330(const unsigned* packed, float* result) {
    WithPrecision([&]<class Real> {
    const unsigned mask = RotationMask();
    const unsigned third = ScaleWord_5ce330<Real>(packed[2] & mask);
    const unsigned second = ScaleWord_5ce330<Real>(packed[1] & mask);
    const unsigned first = ScaleWord_5ce330<Real>(packed[0] & mask);
    float matrix[9];
#if defined(__x86_64__)
    BuildRotation_5c6780(__builtin_bit_cast(float, first), __builtin_bit_cast(float, second),
                        __builtin_bit_cast(float, third), matrix);
    MatrixToQuaternion<3u, true>(matrix, result);
#else
    using RotationFn = void(unsigned, unsigned, unsigned, float*);
    using QuaternionFn = void(const float*, float*);
    ::nfs::CodeAt<RotationFn>(0x005c6780u)(first, second, third, matrix);
    CodeAt<QuaternionFn>(0x005c60e0u)(matrix, result);
#endif
    });
}

// 0x5D1ED0, 123 bytes. The inverse of 0x5CE330: the quaternion `rotation`
// becomes a 3x3 matrix (0x5C6270), the matrix three angles (0x5CE6D0), and
// each angle is scaled by the float at [0x0091DD50], truncated by the CRT
// (0x7C4B80, the product still wide) and masked with [0x008F5928] into
// the three words of `packed`. cdecl, plain ret.
void PackRotation_5d1ed0(const void* rotation, unsigned* packed) {
    WithPrecision([&]<class Real> {
    using ColumnsFn = void(const void*, void*);
    using EulerFn = void(const float*, float*, float*, float*);
    float matrix[9];
    ::nfs::Named<ColumnsFn>(&::nfs::math::QuaternionToColumns)(rotation, matrix);
    float first;
    float second;
    float third;
    ::nfs::Named<EulerFn>(&::nfs::attrib::EulerFromMatrix_5ce6d0)(matrix, &first, &second, &third);
    packed[0] = static_cast<unsigned>(::nfs::math::IntegerConversion::ToInt32(
                    static_cast<Real>(PackScale()) *
                    first)) &
                RotationMask();
    packed[1] = static_cast<unsigned>(::nfs::math::IntegerConversion::ToInt32(
                    static_cast<Real>(PackScale()) *
                    second)) &
                RotationMask();
    packed[2] = static_cast<unsigned>(::nfs::math::IntegerConversion::ToInt32(
                    static_cast<Real>(PackScale()) *
                    third)) &
                RotationMask();
    });
}

}  // namespace nfs::math

NFS_BIND_CODE(0x005c6780, nfs::math::BuildRotation_5c6780);
NFS_DIAGNOSTIC_CODE(0x005c6780, nfs::math::BuildRotation_5c6780);
NFS_BIND_CODE(0x005ce330, nfs::math::Rotate_5ce330);
NFS_DIAGNOSTIC_CODE(0x005ce330, nfs::math::Rotate_5ce330);
NFS_BIND_CODE(0x005d1ed0, nfs::math::PackRotation_5d1ed0);
NFS_DIAGNOSTIC_CODE(0x005d1ed0, nfs::math::PackRotation_5d1ed0);
#if defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x005ce6d0, nfs::attrib::EulerFromMatrix_5ce6d0);
#endif
