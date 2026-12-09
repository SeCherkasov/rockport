#include "game/math/vectors/vector_arithmetic.h"
#if defined(__i386__)
#include "core/x87.h"
#include "game/math/original_data/objects.h"
#include "game/math/original_data/objects.h"
#else
#include "game/math/native_transcendentals.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/f32_nan_selection.h"
#include <bit>
#include <cmath>
#endif

namespace nfs::math {
#if defined(__x86_64__)
namespace {
Calculation SelectDistanceNaN(Calculation left, Calculation right, Calculation result) {
    if (!std::isnan(left) || !std::isnan(right)) return result;
    return std::bit_cast<float>(SelectLoadedFloatNaN(
        std::bit_cast<unsigned>(static_cast<float>(left)),
        std::bit_cast<unsigned>(static_cast<float>(right)),
        std::bit_cast<unsigned>(static_cast<float>(result))));
}
template<class Real>
Calculation DistanceWide(const volatile float* first, const volatile float* second) {
    const auto subtract = [&](unsigned axis) {
        const float loaded = first[axis], memory = second[axis];
        const auto difference = RoundCalculation<Real>(Calculation(loaded) - Calculation(memory));
        if (!std::isnan(loaded) || !std::isnan(memory)) return difference;
        return Calculation(std::bit_cast<float>(SelectLoadedFloatNaN(
            std::bit_cast<unsigned>(loaded), std::bit_cast<unsigned>(memory),
            std::bit_cast<unsigned>(static_cast<float>(difference)))));
    };
    const auto x = subtract(0), y = subtract(1), z = subtract(2);
    const auto zz = RoundCalculation<Real>(z * z);
    const auto yy = RoundCalculation<Real>(y * y);
    const auto xx = RoundCalculation<Real>(x * x);
    const auto zy = SelectDistanceNaN(zz, yy, RoundCalculation<Real>(zz + yy));
    const auto square = SelectDistanceNaN(zy, xx, RoundCalculation<Real>(zy + xx));
    // PC24 rounds the significand, while x87 squares retain their exponent.
    return RoundCalculation<Real>(nfs::SquareRoot(square));
}
}
#endif
Calculation Distance3(const float* a, const float* b) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Calculation {
#else
    using Real = Calculation;
#endif

#if defined(__i386__)
    // 0x0045F340: keep all three differences wide, then square Z/Y/X.
    // The three original differences remain live through FSQRT and its drain.
    Calculation result;
    asm volatile(
                 "flds (%%eax)\n\t"
                 "fsubs (%%ecx)\n\t"
                 "flds 4(%%eax)\n\t"
                 "fsubs 4(%%ecx)\n\t"
                 "flds 8(%%eax)\n\t"
                 "fsubs 8(%%ecx)\n\t"
                 "fld %%st(0)\n\t"
                 "fmul %%st(1), %%st\n\t"
                 "fld %%st(2)\n\t"
                 "fmul %%st(3), %%st\n\t"
                 "faddp %%st, %%st(1)\n\t"
                 "fld %%st(3)\n\t"
                 "fmul %%st(4), %%st\n\t"
                 "faddp %%st, %%st(1)\n\t"
                 "fsqrt\n\t"
                 "fstp %%st(3)\n\t"
                 "fstp %%st(0)\n\t"
                 "fstp %%st(0)"
                 : "=t"(result), "+a"(a), "+c"(b)
                 :
                 : "memory", "st(1)", "st(2)", "st(3)", "st(4)");
    return result;
#else
    return DistanceWide<Real>(a, b);
#endif

#if defined(__x86_64__)
    });
#endif
}

Calculation Distance3Reversed(const float* a, const float* b) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Calculation {
#else
    using Real = Calculation;
#endif

#if defined(__i386__)
    // 0x005C69A0 reverses the two incoming pointers before subtraction.
    // The three original differences remain live through FSQRT and its drain.
    Calculation result;
    asm volatile(
                 "flds (%%eax)\n\t"
                 "fsubs (%%ecx)\n\t"
                 "flds 4(%%eax)\n\t"
                 "fsubs 4(%%ecx)\n\t"
                 "flds 8(%%eax)\n\t"
                 "fsubs 8(%%ecx)\n\t"
                 "fld %%st(0)\n\t"
                 "fmul %%st(1), %%st\n\t"
                 "fld %%st(2)\n\t"
                 "fmul %%st(3), %%st\n\t"
                 "faddp %%st, %%st(1)\n\t"
                 "fld %%st(3)\n\t"
                 "fmul %%st(4), %%st\n\t"
                 "faddp %%st, %%st(1)\n\t"
                 "fsqrt\n\t"
                 "fstp %%st(3)\n\t"
                 "fstp %%st(0)\n\t"
                 "fstp %%st(0)"
                 : "=t"(result), "+a"(b), "+c"(a)
                 :
                 : "memory", "st(1)", "st(2)", "st(3)", "st(4)");
    return result;
#else
    return DistanceWide<Real>(b, a);
#endif

#if defined(__x86_64__)
    });
#endif
}

float* MultiplyAdd3IntoFirst(float* result, const float* base,
                             const float* direction, float amount) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Calculation;
#endif

#if defined(__i386__)
    // 0x0045F640: read the true amount word three times, Y/Z/X; keep
    // all three sums wide until the original X, Y, Z publication sequence.
    float* returned;
    asm volatile(
        "movl %[direction], %%eax\n\t"
        "flds %[amount]\n\t"
        "fmuls 0x4(%%eax)\n\t"
        "movl %[base], %%ecx\n\t"
        "fadds 0x4(%%ecx)\n\t"
        "flds %[amount]\n\t"
        "fmuls 0x8(%%eax)\n\t"
        "fadds 0x8(%%ecx)\n\t"
        "flds %[amount]\n\t"
        "fmuls (%%eax)\n\t"
        "movl %[result], %%eax\n\t"
        "fadds (%%ecx)\n\t"
        "fstps (%%eax)\n\t"
        "fxch %%st(1)\n\t"
        "fstps 0x4(%%eax)\n\t"
        "fstps 0x8(%%eax)"
        : "=&a"(returned)
        : [direction] "m"(direction), [amount] "m"(amount),
          [base] "m"(base), [result] "m"(result)
        : "ecx", "memory", "st", "st(1)", "st(2)");
    return returned;
#else
    const volatile float* input = direction;
    const volatile float* origin = base;
    const Real y = static_cast<Real>(amount) * input[1] + origin[1];
    const Real z = static_cast<Real>(amount) * input[2] + origin[2];
    const Real x = static_cast<Real>(amount) * input[0] + origin[0];
    volatile float* output = result;
    output[0] = static_cast<float>(x);
    output[1] = static_cast<float>(y);
    output[2] = static_cast<float>(z);
    return result;
#endif

#if defined(__x86_64__)
    });
#endif
}

float* MultiplyAdd2IntoFirst(float* result, const float* base,
                             const float* direction, float amount) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Calculation;
#endif

    const float y = static_cast<Real>(amount) * direction[1] + base[1];
    result[0] = static_cast<Real>(amount) * direction[0] + base[0];
    result[1] = y;
    return result;

#if defined(__x86_64__)
    });
#endif
}

void MultiplyAdd4Through(float* result, const float* base,
                         const float* direction, float scale) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Calculation;
#endif

    const float y = static_cast<Real>(scale) * direction[1] + base[1];
    const float z = static_cast<Real>(scale) * direction[2] + base[2];
    const float w = static_cast<Real>(scale) * direction[3] + base[3];
    const float x = static_cast<Real>(scale) * direction[0] + base[0];
    result[3] = w;
    result[0] = x;
    result[1] = y;
    result[2] = z;

#if defined(__x86_64__)
    });
#endif
}
float* Scale4Loose(float* result, const float* source, float scale) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Calculation;
#endif

    const float x = scale * source[0];
    const float y = scale * source[1];
    const float z = scale * source[2];
    const float w = scale * source[3];
    result[0] = x;
    result[1] = y;
    result[2] = z;
    result[3] = w;
    return result;

#if defined(__x86_64__)
    });
#endif
}
void SineCosineOfTurns(const float* turns, float* sine, float* cosine) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Calculation;
#endif

#if defined(__i386__)
    const float angle = turns[0] * *reinterpret_cast<const float*>(NFS_AT_INT(rdata_008A2F94));
    float sineValue, cosineValue;
    __asm__("fsin" : "=t"(sineValue) : "0"(angle));
    *sine = sineValue;
    __asm__("fcos" : "=t"(cosineValue) : "0"(angle));
    *cosine = cosineValue;
#else
    // 0x008A2F94: the binary32 multiplier, rounded before either function.
    volatile float angle = turns[0] * 6.2831855f;
    *sine = static_cast<float>(nfs::Sine(angle));
    *cosine = static_cast<float>(nfs::Cosine(angle));
#endif

#if defined(__x86_64__)
    });
#endif
}
Calculation Length3([[maybe_unused]] const float* value) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Calculation {
#else
    using Real = Calculation;
#endif

#if defined(__i386__)
    // Keep Z/Y/X loads, peak-five x87 evaluation and the unrounded FSQRT
    // reply, with EAX=the raw pointer and unchanged ECX/EDX and caller CW.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax,DWORD PTR [esp+0x4]\n\t"
        "fld DWORD PTR [eax+0x8]\n\t"
        "fld DWORD PTR [eax+0x4]\n\t"
        "fld DWORD PTR [eax]\n\t"
        "fld st(0)\n\t"
        "fmul st,st(1)\n\t"
        "fld st(2)\n\t"
        "fmul st,st(3)\n\t"
        "faddp st(1),st\n\t"
        "fld st(3)\n\t"
        "fmul st,st(4)\n\t"
        "faddp st(1),st\n\t"
        "fsqrt\n\t"
        "fstp st(3)\n\t"
        "fstp st(0)\n\t"
        "fstp st(0)\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
#else
    const volatile float* source = value;
    const Real z = source[2], y = source[1], x = source[0];
    Real sum = (x * x + y * y) + z * z;
    return static_cast<Real>(nfs::SquareRoot(sum));
#endif

#if defined(__x86_64__)
    });
#endif
}

Calculation Length4([[maybe_unused]] const float* value) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Calculation {
#else
    using Real = Calculation;
#endif

#if defined(__i386__)
    // Retain W/Z/Y/X loads, the peak-six original stack and wide FSQRT
    // reply; the formal, caller CW, ECX/EDX and nonvolatile registers stay intact.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax,DWORD PTR [esp+0x4]\n\t"
        "fld DWORD PTR [eax+0xc]\n\t"
        "fld DWORD PTR [eax+0x8]\n\t"
        "fld DWORD PTR [eax+0x4]\n\t"
        "fld DWORD PTR [eax]\n\t"
        "fld st(0)\n\t"
        "fmul st,st(1)\n\t"
        "fld st(2)\n\t"
        "fmul st,st(3)\n\t"
        "faddp st(1),st\n\t"
        "fld st(3)\n\t"
        "fmul st,st(4)\n\t"
        "faddp st(1),st\n\t"
        "fld st(4)\n\t"
        "fmul st,st(5)\n\t"
        "faddp st(1),st\n\t"
        "fsqrt\n\t"
        "fstp st(4)\n\t"
        "fstp st(0)\n\t"
        "fstp st(0)\n\t"
        "fstp st(0)\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
#else
    const volatile float* source = value;
    const Real w = source[3], z = source[2], y = source[1], x = source[0];
    Real sum = ((x * x + y * y) + z * z) + w * w;
    return nfs::SquareRoot(sum);
#endif

#if defined(__x86_64__)
    });
#endif
}

float Dot3(const float* left, const float* right) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#else
    using Real = Calculation;
#endif

    return static_cast<Real>(left[2]) * right[2] + static_cast<Real>(left[1]) * right[1] + static_cast<Real>(left[0]) * right[0];

#if defined(__x86_64__)
    });
#endif
}

float Dot4(const float* left, const float* right) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#else
    using Real = Calculation;
#endif

    return static_cast<Real>(left[3]) * right[3] + static_cast<Real>(left[2]) * right[2] + static_cast<Real>(left[1]) * right[1] +
           static_cast<Real>(left[0]) * right[0];

#if defined(__x86_64__)
    });
#endif
}

float UMath_LengthSquare(const float* v) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#else
    using Real = Calculation;
#endif

    return static_cast<Real>(v[0]) * v[0] + static_cast<Real>(v[1]) * v[1] + static_cast<Real>(v[2]) * v[2];

#if defined(__x86_64__)
    });
#endif
}

const float* Multiply3(const float* left, const float* right, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> const float* {
#else
    using Real = Calculation;
#endif

    result[0] = left[0] * right[0];
    result[1] = left[1] * right[1];
    result[2] = left[2] * right[2];
    return left;

#if defined(__x86_64__)
    });
#endif
}
} // namespace nfs::math
