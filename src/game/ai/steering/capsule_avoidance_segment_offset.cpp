#if !defined(__x86_64__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#endif
#include "game/ai/steering/capsule_avoidance_steering.h"
#if !defined(__x86_64__)
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#endif
#include <bit>
#include <cstdint>
#include <cmath>
#include "game/math/calculation.h"

namespace nfs::ai {
namespace {
template<class Real> struct SegmentKernel {
    using Word = unsigned __attribute__((may_alias));
    using Float = float __attribute__((may_alias));
    union Scalar {
        volatile unsigned bits;
        volatile float value;
    };
    static const volatile float& Value(const volatile std::uintptr_t& bits) {
        return *reinterpret_cast<const volatile Float*>(&bits);
    }
    static unsigned ReadWord(const float* source) {
        return *reinterpret_cast<const volatile Word*>(source);
    }
    static Real ReadValue(const float* source) {
        return *reinterpret_cast<const volatile Float*>(source);
    }
    static const float* Point(std::uintptr_t address) {
        return reinterpret_cast<const float*>(address);
    }
    static const volatile float& Zero() {
#if defined(__x86_64__)
        static const float value = 0.0f; return value;
#else
        return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
#endif
    }
    static const volatile float& Epsilon() {
#if defined(__x86_64__)
        static const float value = 1.0e-20f; return value;
#else
        return *reinterpret_cast<const volatile float*>(NFS_AT(earlySharedFloat1eMinus20));
#endif
    }
    static inline __attribute__((always_inline)) void Ordered(Real& value) {
#if defined(__x86_64__)
        asm volatile("" : : : "memory");
#else
        asm volatile("" : "+t"(value) : : "memory");
#endif
    }
    static inline __attribute__((always_inline)) void Round(volatile unsigned& home,
                                                    Real value) {
#if defined(__x86_64__)
        home = std::bit_cast<unsigned>(static_cast<float>(value));
#else
        asm volatile("fstps %0" : "=m"(home) : "t"(value) : "st", "memory");
#endif
    }
    static inline __attribute__((always_inline)) unsigned Compare(Real& value,
                                                           const volatile float& bound) {
        unsigned short status;
#if defined(__x86_64__)
        const Real other = bound;
        status = std::isunordered(value, other) ? 0x4500u : value < other ? 0x0100u : value == other ? 0x4000u : 0u;
#else
        asm volatile("fcoms %2\n\tfnstsw %%ax"
            : "=a"(status), "+t"(value) : "m"(bound) : "memory");
#endif
        return status;
    }
    static bool Less(unsigned status) { return (status & 0x0500u) == 0x0100u; }
    static bool Greater(unsigned status) { return (status & 0x4100u) == 0; }

    // Capture the two endpoints in the native order. All three differences stay
    // wide until the Z, X and Y homes are published, in that order.
    static const float* Direction(const volatile std::uintptr_t* arguments, unsigned toIndex,
                           unsigned fromIndex, Scalar (&direction)[3]) {
        const auto* const to = Point(arguments[toIndex]);
        const unsigned yBits = ReadWord(to + 1);
        Real x = ReadValue(to);
        Ordered(x);
        const unsigned zBits = ReadWord(to + 2);
        const auto* const from = Point(arguments[fromIndex]);
        x -= ReadValue(from);
        Ordered(x);
        Real y = std::bit_cast<float>(yBits);
        y -= ReadValue(from + 1);
        Ordered(y);
        Real z = std::bit_cast<float>(zBits);
        z -= ReadValue(from + 2);
        Ordered(z);
        Round(direction[2].bits, z);
        Round(direction[0].bits, x);
        Round(direction[1].bits, y);
        return from;
    }

    static Real Dot(const Scalar (&first)[3], const Scalar (&second)[3]) {
        Real sum = first[2].value;
        sum *= second[2].value;
        Ordered(sum);
        Real term = first[1].value;
        term *= second[1].value;
        Ordered(term);
        sum += term;
        Ordered(sum);
        term = first[0].value;
        term *= second[0].value;
        Ordered(term);
        sum += term;
        Ordered(sum);
        return sum;
    }
#if defined(__x86_64__)
    static void Round(volatile std::uintptr_t& home, Real value) {
        *reinterpret_cast<volatile Word*>(&home) = std::bit_cast<unsigned>(static_cast<float>(value));
    }
#endif

    static unsigned long long Compute(volatile std::uintptr_t* words, std::uintptr_t& heldOutput) {
        Scalar first[3], second[3], separation[3];
        const float* const firstFrom = Direction(words, 2, 1, first);
        const float* const secondFrom = Direction(words, 4, 3, second);

        Real x = ReadValue(firstFrom);
        x -= ReadValue(secondFrom);
        Ordered(x);
        const unsigned yBits = ReadWord(firstFrom + 1);
        const unsigned zBits = ReadWord(firstFrom + 2);
        Real y = std::bit_cast<float>(yBits);
        y -= ReadValue(secondFrom + 1);
        Ordered(y);
        Real z = std::bit_cast<float>(zBits);
        z -= ReadValue(secondFrom + 2);
        Ordered(z);
        Round(separation[2].bits, z);
        Round(separation[0].bits, x);
        Round(separation[1].bits, y);

        Round(words[4], Dot(first, first));
        Round(words[1], Dot(second, first));
        Scalar secondLength, alongFirst, alongSecond, determinant, secondDenominator;
        Round(secondLength.bits, Dot(second, second));
        Round(alongFirst.bits, Dot(separation, first));
        // Native uses Wz*Vz, Wy*Vy, then Vx*Wx; operand order also
        // matters for NaN payloads even though finite multiplication commutes.
        Real projectedSecond = separation[2].value;
        projectedSecond *= second[2].value;
        Ordered(projectedSecond);
        Real projectedTerm = separation[1].value;
        projectedTerm *= second[1].value;
        Ordered(projectedTerm);
        projectedSecond += projectedTerm;
        Ordered(projectedSecond);
        projectedTerm = second[0].value;
        projectedTerm *= separation[0].value;
        Ordered(projectedTerm);
        projectedSecond += projectedTerm;
        Round(alongSecond.bits, projectedSecond);
        Real denominator = secondLength.value;
        denominator *= Value(words[4]);
        Ordered(denominator);
        Real square = Value(words[1]);
        square *= Value(words[1]);
        Ordered(square);
        denominator -= square;
        Round(determinant.bits, denominator);
        Real test = determinant.value;
        const unsigned parallelStatus = Compare(test, Epsilon());
        const unsigned determinantBits = determinant.bits;
        secondDenominator.bits = determinantBits;
        words[3] = determinantBits;

        Real firstNumerator;
        if (Less(parallelStatus)) {
            const unsigned projected = alongSecond.bits;
            firstNumerator = Zero();
            Ordered(firstNumerator);
            words[3] = 0x3f800000u;
            words[2] = projected;
            secondDenominator.bits = secondLength.bits;
        } else {
            firstNumerator = alongSecond.value;
            firstNumerator *= Value(words[1]);
            Ordered(firstNumerator);
            Real term = alongFirst.value;
            term *= secondLength.value;
            Ordered(term);
            firstNumerator -= term;
            Ordered(firstNumerator);
            Real secondNumerator = alongSecond.value;
            secondNumerator *= Value(words[4]);
            Ordered(secondNumerator);
            term = alongFirst.value;
            term *= Value(words[1]);
            Ordered(term);
            secondNumerator -= term;
            Round(words[2], secondNumerator);
            if (Less(Compare(firstNumerator, Zero()))) {
                const unsigned projected = alongSecond.bits;
                const unsigned length = secondLength.bits;
                firstNumerator = Zero();
                Ordered(firstNumerator);
                words[2] = projected;
                secondDenominator.bits = length;
            } else if (Greater(Compare(firstNumerator, determinant.value))) {
                firstNumerator = determinant.value;
                Ordered(firstNumerator);
                Real projected = alongSecond.value;
                projected += Value(words[1]);
                Round(words[2], projected);
                secondDenominator.bits = secondLength.bits;
            }
        }

        Real secondNumerator = Value(words[2]);
        if (Less(Compare(secondNumerator, Zero()))) {
            words[2] = 0;
            firstNumerator = alongFirst.value;
            firstNumerator = -firstNumerator;
            Ordered(firstNumerator);
            if (Less(Compare(firstNumerator, Zero()))) {
                firstNumerator = Zero();
            } else if (Greater(Compare(firstNumerator, Value(words[4])))) {
                firstNumerator = Value(words[3]);
            } else {
                words[3] = words[4];
            }
        } else if (Greater(Compare(secondNumerator, secondDenominator.value))) {
            const unsigned end = secondDenominator.bits;
            firstNumerator = Value(words[1]);
            Ordered(firstNumerator);
            words[2] = end;
            Ordered(firstNumerator);
            firstNumerator -= alongFirst.value;
            Ordered(firstNumerator);
            if (Less(Compare(firstNumerator, Zero()))) {
                firstNumerator = Zero();
            } else if (Greater(Compare(firstNumerator, Value(words[4])))) {
                firstNumerator = Value(words[3]);
            } else {
                words[3] = words[4];
            }
        }

        unsigned sign = Compare(firstNumerator, Zero());
        Real magnitude = firstNumerator;
        if (Less(sign)) magnitude = -magnitude;
        if (Less(Compare(magnitude, Epsilon()))) firstNumerator = Zero();
        else firstNumerator /= Value(words[3]);
        Ordered(firstNumerator);

        secondNumerator = Value(words[2]);
        sign = Compare(secondNumerator, Zero());
        // The native reloads the actual numerator after this comparison.
        magnitude = Value(words[2]);
        if (Less(sign)) magnitude = -magnitude;
        Real secondParameter;
        if (Less(Compare(magnitude, Epsilon()))) secondParameter = Zero();
        else {
            secondParameter = Value(words[2]);
            secondParameter /= secondDenominator.value;
        }
        Ordered(secondParameter);

        Scalar secondOffset[3];
        Real secondX = second[0].value;
        Ordered(secondX);
        const std::uintptr_t output = words[0];
        heldOutput = output;
        secondX *= secondParameter;
        Round(secondOffset[0].bits, secondX);
        Round(secondOffset[1].bits, static_cast<Real>(second[1].value) * secondParameter);
        Round(secondOffset[2].bits, static_cast<Real>(second[2].value) * secondParameter);

        Real firstX = first[0].value;
        firstX *= firstNumerator;
        Ordered(firstX);
        Scalar firstY, firstZ;
        Round(firstY.bits, static_cast<Real>(first[1].value) * firstNumerator);
        Round(firstZ.bits, static_cast<Real>(first[2].value) * firstNumerator);
        firstX += separation[0].value;
        Ordered(firstX);
        Round(firstY.bits, static_cast<Real>(firstY.value) + separation[1].value);
        Round(firstZ.bits, static_cast<Real>(firstZ.value) + separation[2].value);
        firstX -= secondOffset[0].value;
        Ordered(firstX);
        Real firstYResult = firstY.value;
        firstYResult -= secondOffset[1].value;
        Ordered(firstYResult);
        Real firstZResult = firstZ.value;
        firstZResult -= secondOffset[2].value;
        Ordered(firstZResult);

        Scalar roundedX, roundedY, roundedZ;
        Round(roundedZ.bits, firstZResult);
        const unsigned resultZ = roundedZ.bits;
        Round(roundedX.bits, firstX);
        auto* const destination = reinterpret_cast<volatile Word*>(output);
        destination[0] = roundedX.bits;
        Round(roundedY.bits, firstYResult);
        const unsigned resultY = roundedY.bits;
        destination[1] = resultY;
        destination[2] = resultZ;
        return (static_cast<unsigned long long>(resultZ) << 32) | resultY;
    }

};
} // namespace

struct __attribute__((may_alias)) CapsuleAvoidanceSteering::SegmentOffsetArguments {
    // S1: output; S2: firstFrom -> dot; S3: firstTo -> second numerator;
    // S4: secondFrom -> first denominator; S5: secondTo -> first squared length.
    volatile std::uintptr_t words[5];
    static_assert(sizeof(words) == 5 * sizeof(void*));
};

void CapsuleAvoidanceSteering::ClosestSegmentOffset(float* output,
    const float* firstFrom, const float* firstTo,
    const float* secondFrom, const float* secondTo) {
    SegmentOffsetArguments arguments{{reinterpret_cast<std::uintptr_t>(output),
        reinterpret_cast<std::uintptr_t>(firstFrom), reinterpret_cast<std::uintptr_t>(firstTo),
        reinterpret_cast<std::uintptr_t>(secondFrom), reinterpret_cast<std::uintptr_t>(secondTo)}};
    std::uintptr_t heldOutput;
    ComputeSegmentOffset(arguments, heldOutput);
}

unsigned long long CapsuleAvoidanceSteering::ComputeSegmentOffset(
    SegmentOffsetArguments& arguments, std::uintptr_t& heldOutput) {
    return math::WithPrecision([&]<class Real> {
        return SegmentKernel<Real>::Compute(arguments.words, heldOutput);
    });
}
#if !defined(__x86_64__)

unsigned CapsuleAvoidanceSteering::ClosestSegmentOffsetEntry(
    float*, const float*, const float*, const float*, const float*) {
    // Borrow actual S1..S5, and retain the captured output independently of
    // final stores that may alias those argument homes. Cdecl leaves all five.
    asm volatile("subl $4,%%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "leal 8(%%esp),%%eax\n\tmovl %%esp,%%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "movl (%%esp),%%ecx\n\taddl $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ComputeSegmentOffset) : "memory");
}
#endif
}  // namespace nfs::ai
#if !defined(__x86_64__)
NFS_BIND_CODE(0x00409f90, nfs::ai::CapsuleAvoidanceSteering::ClosestSegmentOffsetEntry);
NFS_DIAGNOSTIC_CODE(0x00409f90, nfs::ai::CapsuleAvoidanceSteering::ClosestSegmentOffsetEntry);
#endif
