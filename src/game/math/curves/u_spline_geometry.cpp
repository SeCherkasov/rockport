#include "game/math/curves/curve_operands.h"
#if defined(__x86_64__)
#define NFS_CURVE_REAL Real
#else
#define NFS_CURVE_REAL ::nfs::math::Calculation
#endif
#include "game/math/calculation.h"
#include <cstdint>
#include "game/math/calculation.h"
#if !defined(__x86_64__)
#include "core/original_data/shared/shared_numeric_constants.h"
#endif
#if !defined(__x86_64__)
#include "core/original_data/shared/shared_float_operands.h"
#endif
#if !defined(__x86_64__)
#include "game/math/original_data/objects.h"
#endif
#include "game/math/transforms/transform.h"
#include "game/math/curves/u_spline.h"
#include "game/math/curves/curve_basis_tables.h"
#include "game/math/matrices/matrix.h"
#include "core/original.h"
#if !defined(__x86_64__)
#include "core/original_data/shared/objects.h"
#endif
#if !defined(__x86_64__)
#include "game/memory/original_data/objects.h"
#endif
#if !defined(__x86_64__)
#include "game/attrib/original_data/objects.h"
#endif

namespace nfs::math {
void PublishUnitVector_40feb0(const float*, float*);
void CrossProduct_444dc0(const float*, const float*, float*);
namespace {
template<class T> T& Global(std::uintptr_t address) { return *reinterpret_cast<T*>(address); }
#if defined(__x86_64__)
template<class Real> Real Sqrt(Real value) {
    if constexpr (sizeof(Real) == sizeof(float)) return __builtin_sqrtf(value);
    else return __builtin_sqrt(value);
}
template<class Real> Real CappedQuotient(Real numerator, Real cube) {
    Real clamped;
    if (cube < ::nfs::math::CurveOperands::GeometryEpsilon()) {
        clamped = cube >= ::nfs::math::CurveOperands::NegativeGeometryEpsilon() ? cube
                                               : ::nfs::math::CurveOperands::NegativeGeometryEpsilon();
    } else {
        clamped = ::nfs::math::CurveOperands::GeometryEpsilon();
    }
    if (cube == clamped) {
        return ::nfs::math::CurveOperands::MillisecondsPerSecond();
    }
    return numerator / cube;
}
#else
::nfs::math::Calculation Sqrt(::nfs::math::Calculation value) {
#if defined(__x86_64__)
    return __builtin_sqrt(value);
#else
    ::nfs::math::Calculation result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
#endif
}
::nfs::math::Calculation CappedQuotient(::nfs::math::Calculation numerator, ::nfs::math::Calculation cube) {
    ::nfs::math::Calculation clamped;
    if (cube < ::nfs::math::CurveOperands::GeometryEpsilon()) {
        clamped = cube >= ::nfs::math::CurveOperands::NegativeGeometryEpsilon() ? cube
                                               : ::nfs::math::CurveOperands::NegativeGeometryEpsilon();
    } else {
        clamped = ::nfs::math::CurveOperands::GeometryEpsilon();
    }
    if (cube == clamped) {
        return ::nfs::math::CurveOperands::MillisecondsPerSecond();
    }
    return numerator / cube;
}
#endif
}  // namespace

// 0x005d0bf0: guarded raw row stores; the last two input rows cross.
void USpline::SetGeometry(const unsigned* first, const unsigned* second,
                          const unsigned* third, const unsigned* fourth) {
    if (nodes.count > 1u) {
        return;
    }
    basisKind = 0;

    controlRows[0][0] = first[0];
    controlRows[0][1] = first[1];
    controlRows[0][2] = first[2];

    controlRows[1][0] = second[0];
    controlRows[1][1] = second[1];
    controlRows[1][2] = second[2];

    controlRows[2][0] = fourth[0];
    controlRows[2][1] = fourth[1];
    controlRows[2][2] = fourth[2];

    controlRows[3][0] = third[0];
    controlRows[3][1] = third[1];
    controlRows[3][2] = third[2];

    controlRows[0][3] = 0;
    controlRows[1][3] = 0;
    controlRows[2][3] = 0;
    controlRows[3][3] = 0;
}

void USpline::EvaluateBasis(unsigned parameterWord, float* result,
                           const void* firstBasis, const void* secondBasis) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#endif

    const float parameter = __builtin_bit_cast(float, parameterWord);
    float powers[4];
    powers[0] = static_cast<float>(static_cast<NFS_CURVE_REAL>(parameter) * parameter * parameter);
    powers[1] = static_cast<float>(static_cast<NFS_CURVE_REAL>(parameter) * parameter);
    // The original copies this component with MOV, preserving NaN payload bits.
    // Reload the raw word so the compiler cannot reuse its x87 parameter value.
    volatile unsigned parameter_bits = parameterWord;
    const unsigned copied_parameter_bits = parameter_bits;
    __builtin_memcpy(&powers[2], &copied_parameter_bits,
                     sizeof(copied_parameter_bits));
    powers[3] = 1.0f;

    float basis[16];
    const unsigned kind = static_cast<volatile USpline*>(this)->basisKind;
    static_cast<const Matrix4*>(kind == 1 ? secondBasis : firstBasis)->Multiply(
        *reinterpret_cast<const Matrix4*>(this),
        *reinterpret_cast<Matrix4*>(basis));
    reinterpret_cast<const Matrix4*>(basis)->TransformFour(powers, result);
    // Native publishes W with MOV before the caller reloads kind; output may alias this.
    using RawWord = unsigned __attribute__((may_alias));
    reinterpret_cast<volatile RawWord*>(result)[3] = 0x3f800000u;

#if defined(__x86_64__)
    });
#endif
}

// 0x005d0c70: kind is read again after the transform.
void USpline::Evaluate(unsigned parameterWord, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#endif

    EvaluateBasis(parameterWord, result, CurveBasisMatrix(CurveBasis::Bezier),
                  CurveBasisMatrix(CurveBasis::Interpolating));
    if (static_cast<volatile USpline*>(this)->basisKind == 1) {
        const float scale = ::nfs::math::CurveOperands::Half();
        result[0] = result[0] * scale;
        result[1] = result[1] * scale;
        result[2] = result[2] * scale;
    }

#if defined(__x86_64__)
    });
#endif
}
void USpline::Derivative(unsigned parameterWord, float* result) {
    EvaluateBasis(parameterWord, result, CurveBasisMatrix(CurveBasis::BezierDerivative),
                  CurveBasisMatrix(CurveBasis::InterpolatingDerivative));
}
void USpline::SecondDerivative(unsigned parameterWord, float* result) {
    EvaluateBasis(parameterWord, result, CurveBasisMatrix(CurveBasis::BezierSecondDerivative),
                  CurveBasisMatrix(CurveBasis::InterpolatingSecondDerivative));
}
void USpline::Tangent(unsigned parameterWord, float* result) {
    Derivative(parameterWord, result);
    PublishUnitVector_40feb0(result, result);
}
::nfs::math::Calculation USpline::Curvature(unsigned parameterWord) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Calculation {
#endif

    float first[4];
    float second[4];
    float cross[4];
    // The original forwards the parameter as a raw DWORD to both helpers.
    // Keep the word barrier so forwarding does not quiet a signaling NaN.
    volatile unsigned parameter_bits = parameterWord;
    Derivative(parameter_bits, first);
    SecondDerivative(parameter_bits, second);
    ::nfs::math::CrossProduct_444dc0(first, second, cross);

    NFS_CURVE_REAL magnitude = Sqrt((static_cast<NFS_CURVE_REAL>(cross[0]) * cross[0] + static_cast<NFS_CURVE_REAL>(cross[2]) * cross[2]) +
                                 static_cast<NFS_CURVE_REAL>(cross[1]) * cross[1]);
    if (cross[1] < ::nfs::math::CurveOperands::Zero()) {
        magnitude = -magnitude;
    }

    const NFS_CURVE_REAL tangent = Sqrt(
        (static_cast<NFS_CURVE_REAL>(first[2]) * first[2] + static_cast<NFS_CURVE_REAL>(first[1]) * first[1]) + static_cast<NFS_CURVE_REAL>(first[0]) * first[0]);
    return CappedQuotient(magnitude, tangent * (tangent * tangent));

#if defined(__x86_64__)
    });
#endif
}
::nfs::math::Calculation USpline::CurvatureXZ(unsigned parameterWord) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Calculation {
#endif

    float first[4];
    float second[4];
    // The original forwards the parameter as a raw DWORD to both helpers.
    // Keep the word barrier so forwarding does not quiet a signaling NaN.
    volatile unsigned parameter_bits = parameterWord;
    Derivative(parameter_bits, first);
    SecondDerivative(parameter_bits, second);

    const NFS_CURVE_REAL length =
        Sqrt(static_cast<NFS_CURVE_REAL>(first[0]) * first[0] + static_cast<NFS_CURVE_REAL>(first[2]) * first[2]);
    // The original stores the two-dimensional cross product (`fstp DWORD PTR
    // [esp+0x24]` at 0x005D2EAA) and reads it back as the dividend of the
    // `fdivr` below, so the numerator is rounded and the divisor is not. A
    // plain `const float` here would not round it: the expression is made of
    // floats alone, and at -O3 the value stays on the register stack at full
    // width. The slot is what forces the store.
    volatile float rounding = static_cast<NFS_CURVE_REAL>(second[2]) * first[0] - static_cast<NFS_CURVE_REAL>(second[0]) * first[2];
    const float cross = rounding;
    return CappedQuotient(static_cast<NFS_CURVE_REAL>(cross), length * (length * length));

#if defined(__x86_64__)
    });
#endif
}
}  // namespace nfs::math
