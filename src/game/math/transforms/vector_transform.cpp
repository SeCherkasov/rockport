#include "game/math/native_exponent.h"
#include "game/math/calculation.h"
#include <bit>
#include <cmath>
#include <type_traits>
#include "game/math/transforms/transform.h"

namespace nfs::math {
namespace {
using Word = unsigned __attribute__((may_alias));

#if defined(__x86_64__)
// x87 PC24 retains exponents below binary32 while rotating a tiny vector.
// Raising all inputs by 2^128 keeps every product and sum normal for matrix
// coefficients in [2^-64, 2^65). The smallest nonzero input then has exponent
// -21, so even cancellation between 24-bit products stays above 2^-109.
// Only the final store returns to the original exponent and can underflow.
bool RotateTinyVector(const float* values, const volatile float* matrix,
                      unsigned column, volatile float* output) {
    unsigned maximum = 0;
    for (unsigned i = 0; i != 3; ++i) {
        const unsigned magnitude = std::bit_cast<unsigned>(values[i]) & 0x7fffffffu;
        if (magnitude > maximum) maximum = magnitude;
    }
    if (maximum == 0 || maximum >= 0x0e000000u) return false; // 2^-99
    const float z = matrix[8 + column];
    const float y = matrix[4 + column];
    const float x = matrix[column];
    const float coefficients[] = {z, y, x};
    for (const float coefficient : coefficients) {
        const unsigned magnitude = std::bit_cast<unsigned>(coefficient) & 0x7fffffffu;
        if (magnitude != 0 && (magnitude < 0x1f800000u || magnitude >= 0x60000000u))
            return false;
    }
    const float scaledZ = static_cast<float>(::nfs::math::NativeLdexp(double(values[2]), 128));
    const float scaledY = static_cast<float>(::nfs::math::NativeLdexp(double(values[1]), 128));
    const float scaledX = static_cast<float>(::nfs::math::NativeLdexp(double(values[0]), 128));
    float value = scaledZ * z;
    value += scaledY * y;
    value += scaledX * x;
    output[column] = static_cast<float>(::nfs::math::NativeLdexp(double(value), -128));
    return true;
}
#endif

// Native 401670/486610 use the same two-slot x87 graph. Keep its three
// FSTP32 boundaries and matrix reads after earlier output stores: the output
// may overlap the matrix. Only points add the translation row.
template<class Real, bool Point, class Input, class Output>
void Transform(const Input& actualInput, const void* const& actualMatrix,
               const Output& actualOutput) {
    const auto* input = reinterpret_cast<const volatile Word*>(
        static_cast<const volatile Input&>(actualInput));
    const Word x = input[0];
    const Word y = input[1];
    const Word z = input[2];
#if defined(__x86_64__)
    const float values[] = {std::bit_cast<float>(x), std::bit_cast<float>(y), std::bit_cast<float>(z)};
    const auto* matrix = static_cast<const volatile float*>(actualMatrix);
    auto* output = static_cast<volatile float*>(actualOutput);
    for (unsigned column = 0; column != 3; ++column) {
        if constexpr (std::is_same_v<Real, float> && !Point) {
            if (RotateTinyVector(values, matrix, column, output)) continue;
        }
        Real value = Real(values[2]) * matrix[8 + column];
        value += Real(values[1]) * matrix[4 + column];
        value += Real(values[0]) * matrix[column];
        if constexpr (Point) value += matrix[12 + column];
        output[column] = static_cast<float>(value);
    }
#else
    __asm__ volatile(
        "flds %[z]\n\t"
        "mov %[matrix],%%eax\n\t"
        "fmuls 0x20(%%eax)\n\t"
        "flds %[y]\n\t"
        "fmuls 0x10(%%eax)\n\t"
        "mov %[output],%%ecx\n\t"
        "faddp %%st,%%st(1)\n\t"
        "flds %[x]\n\t"
        "fmuls (%%eax)\n\t"
        "faddp %%st,%%st(1)\n\t"
        ".if %c[point]\n\t"
        "fadds 0x30(%%eax)\n\t"
        ".endif\n\t"
        "fstps (%%ecx)\n\t"
        "flds %[z]\n\t"
        "fmuls 0x24(%%eax)\n\t"
        "flds %[y]\n\t"
        "fmuls 0x14(%%eax)\n\t"
        "faddp %%st,%%st(1)\n\t"
        "flds %[x]\n\t"
        "fmuls 0x4(%%eax)\n\t"
        "faddp %%st,%%st(1)\n\t"
        ".if %c[point]\n\t"
        "fadds 0x34(%%eax)\n\t"
        ".endif\n\t"
        "fstps 0x4(%%ecx)\n\t"
        "flds %[z]\n\t"
        "fmuls 0x28(%%eax)\n\t"
        "flds %[y]\n\t"
        "fmuls 0x18(%%eax)\n\t"
        "faddp %%st,%%st(1)\n\t"
        "flds %[x]\n\t"
        "fmuls 0x8(%%eax)\n\t"
        "faddp %%st,%%st(1)\n\t"
        ".if %c[point]\n\t"
        "fadds 0x38(%%eax)\n\t"
        ".endif\n\t"
        "fstps 0x8(%%ecx)"
        :
        : [x] "m"(x), [y] "m"(y), [z] "m"(z),
          [matrix] "m"(actualMatrix), [output] "m"(actualOutput),
          [point] "i"(Point)
        : "eax", "ecx", "memory", "st", "st(1)");
#endif
}
}  // namespace

void Matrix4::Rotate(const float* vector, float* result) const {
    const void* input = vector;
    const void* matrix = this;
    void* output = result;
    RotateArguments(input, matrix, output);
}

void Matrix4::TransformPoint(const float* point, float* result) const {
    const void* matrix = this;
    TransformPointArguments(point, matrix, result);
}

void Matrix4::RotateDirection(const float* vector, float* result) const {
    float* const output = result;
    Rotate(vector, output);
    reinterpret_cast<volatile Word*>(output)[3] = 0;
}

void Matrix4::RotateArguments(const void* const& vector,
                              const void* const& matrix,
                              void* const& result) {
    WithPrecision([&]<class Real> { Transform<Real, false>(vector, matrix, result); });
}

void Matrix4::TransformPointArguments(const float* const& point,
                                      const void* const& matrix,
                                      float* const& result) {
    WithPrecision([&]<class Real> { Transform<Real, true>(point, matrix, result); });
}

void Matrix4::TransformFour(const float* vector, float* result) const {
    const void* matrix = this;
    TransformFourArguments(vector, matrix, result);
}

// 4fa510 snapshots all four input words, then publishes one rounded column
// at a time. Matrix/output overlap keeps the original forward observations.
void Matrix4::TransformFourArguments(const float* const& vector,
                                     const void* const& matrix,
                                     float* const& result) {
    const auto* input = reinterpret_cast<const volatile Word*>(
        static_cast<const float* const volatile&>(vector));
    const Word x = input[0];
    const Word y = input[1];
    const Word z = input[2];
    const Word w = input[3];
#if defined(__x86_64__)
    WithPrecision([&]<class Real> {
    const float values[] = {std::bit_cast<float>(x), std::bit_cast<float>(y), std::bit_cast<float>(z), std::bit_cast<float>(w)};
    const auto* coefficients = static_cast<const volatile float*>(matrix);
    auto* output = static_cast<volatile float*>(result);
    for (unsigned column = 0; column != 4; ++column) {
        Real value = Real(values[3]) * coefficients[12 + column];
        value += Real(values[2]) * coefficients[8 + column];
        value += Real(values[1]) * coefficients[4 + column];
        value += Real(values[0]) * coefficients[column];
        output[column] = static_cast<float>(value);
    }
    });
#else
    __asm__ volatile(
        "mov %[matrix],%%eax\n\t"
        "flds %[w]\n\t"
        "fmuls 0x30(%%eax)\n\t"
        "flds %[z]\n\t"
        "mov %[output],%%ecx\n\t"
        "fmuls 0x20(%%eax)\n\t"
        "faddp %%st,%%st(1)\n\t"
        "flds %[y]\n\t"
        "fmuls 0x10(%%eax)\n\t"
        "faddp %%st,%%st(1)\n\t"
        "flds %[x]\n\t"
        "fmuls 0x0(%%eax)\n\t"
        "faddp %%st,%%st(1)\n\t"
        "fstps 0x0(%%ecx)\n\t"
        "flds %[w]\n\t"
        "fmuls 0x34(%%eax)\n\t"
        "flds %[z]\n\t"
        "fmuls 0x24(%%eax)\n\t"
        "faddp %%st,%%st(1)\n\t"
        "flds %[y]\n\t"
        "fmuls 0x14(%%eax)\n\t"
        "faddp %%st,%%st(1)\n\t"
        "flds %[x]\n\t"
        "fmuls 0x4(%%eax)\n\t"
        "faddp %%st,%%st(1)\n\t"
        "fstps 0x4(%%ecx)\n\t"
        "flds %[w]\n\t"
        "fmuls 0x38(%%eax)\n\t"
        "flds %[z]\n\t"
        "fmuls 0x28(%%eax)\n\t"
        "faddp %%st,%%st(1)\n\t"
        "flds %[y]\n\t"
        "fmuls 0x18(%%eax)\n\t"
        "faddp %%st,%%st(1)\n\t"
        "flds %[x]\n\t"
        "fmuls 0x8(%%eax)\n\t"
        "faddp %%st,%%st(1)\n\t"
        "fstps 0x8(%%ecx)\n\t"
        "flds %[w]\n\t"
        "fmuls 0x3c(%%eax)\n\t"
        "flds %[z]\n\t"
        "fmuls 0x2c(%%eax)\n\t"
        "faddp %%st,%%st(1)\n\t"
        "flds %[y]\n\t"
        "fmuls 0x1c(%%eax)\n\t"
        "faddp %%st,%%st(1)\n\t"
        "flds %[x]\n\t"
        "fmuls 0xc(%%eax)\n\t"
        "faddp %%st,%%st(1)\n\t"
        "fstps 0xc(%%ecx)\n\t"
        :
        : [x] "m"(x), [y] "m"(y), [z] "m"(z), [w] "m"(w),
          [matrix] "m"(matrix), [output] "m"(result)
        : "eax", "ecx", "memory", "st", "st(1)");
#endif
}
}  // namespace nfs::math
