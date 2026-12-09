#include "game/math/legacy/rawmath.h"
#include "game/math/vectors/vector_normalization.h"
#include "game/math/scalar/near_zero.h"
#if defined(__i386__)
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"
#else
#include "game/math/precision_arithmetic.h"
#include <emmintrin.h>
#include <cmath>
#include <bit>
#endif

namespace nfs::math {
namespace {
using RawWord = unsigned __attribute__((may_alias));
using Wide = VectorScalar;

#if defined(__i386__)

const volatile float& Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}

// Reverse component loads and wide association precede the sole F32 sum store.
void SumThree(const float* source, void* scratch) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Calculation;
#endif

    asm volatile(
        "flds 8(%[source])\n\t"
        "flds 4(%[source])\n\t"
        "flds (%[source])\n\t"
        "fld %%st(0)\n\t"
        "fmul %%st(1), %%st\n\t"
        "fld %%st(2)\n\t"
        "fmul %%st(3), %%st\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fld %%st(3)\n\t"
        "fmul %%st(4), %%st\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fstps %[sum]\n\t"
        "fstp %%st(0)\n\t"
        "fstp %%st(0)\n\t"
        "fstp %%st(0)"
        : [sum] "=m"(*static_cast<volatile RawWord*>(scratch))
        : [source] "r"(source)
        : "st", "st(1)", "st(2)", "st(3)", "st(4)", "memory");

#if defined(__x86_64__)
    });
#endif
}

void SumFour(const float* source, void* scratch) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Calculation;
#endif

    asm volatile(
        "flds 12(%[source])\n\t"
        "flds 8(%[source])\n\t"
        "flds 4(%[source])\n\t"
        "flds (%[source])\n\t"
        "fld %%st(0)\n\t"
        "fmul %%st(1), %%st\n\t"
        "fld %%st(2)\n\t"
        "fmul %%st(3), %%st\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fld %%st(3)\n\t"
        "fmul %%st(4), %%st\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fld %%st(4)\n\t"
        "fmul %%st(5), %%st\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fstps %[sum]\n\t"
        "fstp %%st(0)\n\t"
        "fstp %%st(0)\n\t"
        "fstp %%st(0)\n\t"
        "fstp %%st(0)"
        : [sum] "=m"(*static_cast<volatile RawWord*>(scratch))
        : [source] "r"(source)
        : "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "memory");

#if defined(__x86_64__)
    });
#endif
}

Wide RootFromScratch(const void* scratch) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Wide {
#else
    using Real = Calculation;
#endif

    auto* const root = Named<SquareRootRawFn>(&SquareRootRaw);
    Wide result;
    // The sum is raw-pushed from the argument cell; no operand is ESP-relative
    // after the push. The proven root leaves its full-width result in ST0.
    asm volatile(
        "pushl %[sum]\n\t"
        "call *%[root]\n\t"
        "addl $4, %%esp"
        : "=t"(result)
        : [sum] "m"(*static_cast<const volatile RawWord*>(scratch)), [root] "r"(root)
        : "eax", "ecx", "edx", "cc", "memory", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;

#if defined(__x86_64__)
    });
#endif
}

Wide GatedZero(const void* scratch, unsigned& status) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Wide {
#else
    using Real = Calculation;
#endif

    Wide zero;
    asm volatile(
        "flds %[zero]\n\t"
        "flds %[sum]\n\t"
        "fcomps %[gate]\n\t"
        "fnstsw %%ax"
        : "=t"(zero), "=&a"(status)
        : [zero] "m"(Constant(NFS_AT(sharedFloatZero))),
          [sum] "m"(*static_cast<const volatile RawWord*>(scratch)),
          [gate] "m"(nearZeroThreshold)
        : "st(1)", "memory");
    return zero;

#if defined(__x86_64__)
    });
#endif
}

Wide ReciprocalOrZero(Wide length) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Wide {
#else
    using Real = Calculation;
#endif

    asm volatile(
        "flds %[zero]\n\t"
        "fld %%st(1)\n\t"
        "fucompp\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x44, %%ah\n\t"
        "jnp 1f\n\t"
        "fdivrs %[one]\n\t"
        "jmp 2f\n\t"
        "1: fstp %%st(0)\n\t"
        "flds %[zero]\n\t"
        "2:"
        : "+t"(length)
        : [zero] "m"(Constant(NFS_AT(sharedFloatZero))),
          [one] "m"(Constant(NFS_AT(sharedUnitAndBaseInterface)))
        : "eax", "st(1)", "cc", "memory");
    return length;

#if defined(__x86_64__)
    });
#endif
}

float* PublishThree(const float* source, float* const& destination, Wide scale) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Calculation;
#endif

    float* result;
    // Capture the actual destination cell only after RootFromScratch. Each later
    // source component is reloaded after the preceding destination publication.
    asm volatile(
        "movl %[destination], %%eax\n\t"
        "fld %%st(0)\n\t"
        "fmuls (%%esi)\n\t"
        "fstps (%%eax)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 4(%%esi)\n\t"
        "fstps 4(%%eax)\n\t"
        "fmuls 8(%%esi)\n\t"
        "fstps 8(%%eax)"
        : "=&a"(result)
        : "S"(source), [destination] "m"(destination), "t"(scale)
        : "st", "st(1)", "memory");
    return result;

#if defined(__x86_64__)
    });
#endif
}

Wide ScaleThreeIfNonzero(float* vector, Wide length) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Wide {
#else
    using Real = Calculation;
#endif

    asm volatile(
        "flds %[zero]\n\t"
        "fld %%st(1)\n\t"
        "fucompp\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x44, %%ah\n\t"
        "jnp 1f\n\t"
        "flds %[one]\n\t"
        "fdiv %%st(1), %%st\n\t"
        "fld %%st(0)\n\t"
        "fmuls (%%esi)\n\t"
        "fstps (%%esi)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 4(%%esi)\n\t"
        "fstps 4(%%esi)\n\t"
        "fmuls 8(%%esi)\n\t"
        "fstps 8(%%esi)\n\t"
        "1:"
        : "+t"(length)
        : "S"(vector), [zero] "m"(Constant(NFS_AT(sharedFloatZero))),
          [one] "m"(Constant(NFS_AT(sharedUnitAndBaseInterface)))
        : "eax", "st(1)", "st(2)", "cc", "memory");
    return length;

#if defined(__x86_64__)
    });
#endif
}

Wide ScaleFourIfNonzero(float* vector, Wide length) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Wide {
#else
    using Real = Calculation;
#endif

    asm volatile(
        "flds %[zero]\n\t"
        "fld %%st(1)\n\t"
        "fucompp\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x44, %%ah\n\t"
        "jnp 1f\n\t"
        "flds %[one]\n\t"
        "fdiv %%st(1), %%st\n\t"
        "fld %%st(0)\n\t"
        "fmuls (%%esi)\n\t"
        "fstps (%%esi)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 4(%%esi)\n\t"
        "fstps 4(%%esi)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 8(%%esi)\n\t"
        "fstps 8(%%esi)\n\t"
        "fmuls 12(%%esi)\n\t"
        "fstps 12(%%esi)\n\t"
        "1:"
        : "+t"(length)
        : "S"(vector), [zero] "m"(Constant(NFS_AT(sharedFloatZero))),
          [one] "m"(Constant(NFS_AT(sharedUnitAndBaseInterface)))
        : "eax", "st(1)", "st(2)", "cc", "memory");
    return length;

#if defined(__x86_64__)
    });
#endif
}
#else
template<class Real>
float NormalizedProduct(Wide scale, float component) {
    const Wide product = scale * Wide(component);
    if constexpr (sizeof(Real) == sizeof(float)) {
        // Only subnormal publications need separate PC24 and FSTP32
        // rounding. Ordinary components retain one native float conversion.
        if (product != 0 && std::fabs(product) < 0x1p-126)
            return StoreCalculation32(RoundCalculation<Real>(product));
    }
    return StoreCalculation32(product);
}
// The sum rounds to binary32 before both the gate and FSQRT in the original.
// Each input is binary32, so its product is exact in binary64. Keep the
// original x/y/z/w association and the component publication order.
float SquaredLength(const float* vector, unsigned count) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#else
    using Real = Calculation;
#endif

    const volatile float* source = vector;
    const float fw = count == 4 ? source[3] : 0.0f;
    const float fz = source[2], fy = source[1], fx = source[0];
    if constexpr (sizeof(Real) == sizeof(float)) {
        const auto ordinary = [](float value) {
            const unsigned magnitude = std::bit_cast<unsigned>(value) & 0x7fffffffu;
            return magnitude == 0 || (magnitude >= 0x21800000u && magnitude <= 0x5d800000u);
        };
        // Here every nonzero square and every sum remains normal binary32.
        if (ordinary(fx) && ordinary(fy) && ordinary(fz) && ordinary(fw)) {
            float sum = (fx * fx + fy * fy) + fz * fz;
            if (count == 4) sum += fw * fw;
            return sum;
        }
    }
    const Wide w = fw, z = fz, y = fy, x = fx;
    const auto round = [](Wide value) { return RoundCalculation<Real>(value); };
    // PC24 rounds each operation's significand, retaining every binary32
    // input's squared exponent until the FSTP32 sum. Rescaling components
    // through float loses small nonzero addends under directed rounding.
    Wide sum = round(round(round(x * x) + round(y * y)) + round(z * z));
    if (count == 4) sum = round(sum + round(w * w));
    volatile float rounded = static_cast<float>(sum);
    return rounded;

#if defined(__x86_64__)
    });
#endif
}
Wide Root(float value) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Wide {
#else
    using Real = Calculation;
#endif

    if constexpr (sizeof(Real) == sizeof(float))
        return _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(value)));
    else
        return _mm_cvtsd_f64(_mm_sqrt_sd(_mm_setzero_pd(), _mm_set_sd(value)));

#if defined(__x86_64__)
    });
#endif
}
Wide ReciprocalOrZero(Wide length) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Wide {
#else
    using Real = Calculation;
#endif

    const Real value = static_cast<Real>(length);
    return value == Real(0) ? Real(0) : Real(1) / value;

#if defined(__x86_64__)
    });
#endif
}
float* PublishThree(const float* source, float* const& destination, Wide scale) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Calculation;
#endif

    float* const result = static_cast<float* const volatile&>(destination);
    const volatile float* input = source;
    volatile float* output = result;
    // FMUL rounds at PC24 before FSTP32 rounds a subnormal destination.
    output[0] = NormalizedProduct<Real>(scale, input[0]);
    output[1] = NormalizedProduct<Real>(scale, input[1]);
    output[2] = NormalizedProduct<Real>(scale, input[2]);
    return result;

#if defined(__x86_64__)
    });
#endif
}
Wide ScaleInPlace(float* vector, unsigned count) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Wide {
#else
    using Real = Calculation;
#endif

    const Real length = Root(SquaredLength(vector, count));
    if (length != 0.0) {
        const Real scale = Real(1.0) / length;
        volatile float* output = vector;
        for (unsigned i = 0; i < count; ++i) {
            output[i] = NormalizedProduct<Real>(scale, output[i]);
        }
    }
    return length;

#if defined(__x86_64__)
    });
#endif
}
#endif
}  // namespace

float* VectorNormalization::IntoGated(const float* source, float* destination) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Calculation;
#endif

    return IntoGatedArguments(source, destination);

#if defined(__x86_64__)
    });
#endif
}
void VectorNormalization::IntoOrZero(const float* source, float* destination) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Calculation;
#endif

    IntoOrZeroArguments(source, destination);

#if defined(__x86_64__)
    });
#endif
}
float* VectorNormalization::GatedInPlace(float* vector) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Calculation;
#endif

    return IntoGated(vector, vector);

#if defined(__x86_64__)
    });
#endif
}
VectorScalar VectorNormalization::ThreeInPlace(float* vector) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> VectorScalar {
#else
    using Real = Calculation;
#endif

#if defined(__i386__)
    RawWord sum;
    SumThree(vector, &sum);
    return ScaleThreeIfNonzero(vector, RootFromScratch(&sum));
#else
    return ScaleInPlace(vector, 3);
#endif

#if defined(__x86_64__)
    });
#endif
}
VectorScalar VectorNormalization::FourInPlace(float* vector) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> VectorScalar {
#else
    using Real = Calculation;
#endif

    return FourInPlaceArgument(vector);

#if defined(__x86_64__)
    });
#endif
}
float* VectorNormalization::IntoGatedArguments(const float*& source, float* const& destination) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Calculation;
#endif

    const float* const captured = static_cast<const float* const volatile&>(source);
#if defined(__i386__)
    SumThree(captured, &source);
    unsigned status;
    Wide scale = GatedZero(&source, status);
    if ((status & 0x4100u) == 0) {
        scale = ReciprocalOrZero(RootFromScratch(&source));
    }
#else
    const float sum = SquaredLength(captured, 3);
    const Wide scale = sum > nearZeroThreshold ? ReciprocalOrZero(Root(sum)) : 0.0;
#endif
    return PublishThree(captured, destination, scale);

#if defined(__x86_64__)
    });
#endif
}
void VectorNormalization::IntoOrZeroArguments(const float*& source, float* const& destination) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Calculation;
#endif

    const float* const captured = static_cast<const float* const volatile&>(source);
#if defined(__i386__)
    SumThree(captured, &source);
    const Wide scale = ReciprocalOrZero(RootFromScratch(&source));
#else
    const Wide scale = ReciprocalOrZero(Root(SquaredLength(captured, 3)));
#endif
    PublishThree(captured, destination, scale);

#if defined(__x86_64__)
    });
#endif
}
VectorScalar VectorNormalization::FourInPlaceArgument(float*& vector) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> VectorScalar {
#else
    using Real = Calculation;
#endif

    float* const captured = static_cast<float* const volatile&>(vector);
#if defined(__i386__)
    SumFour(captured, &vector);
    return ScaleFourIfNonzero(captured, RootFromScratch(&vector));
#else
    return ScaleInPlace(captured, 4);
#endif

#if defined(__x86_64__)
    });
#endif
}
}  // namespace nfs::math

namespace nfs::attrib {
// 4884A0: FSTP32 rounds the squared sum before the root; FUCOMPP only
// selects the zero path on equality. Each publication rereads its source,
// retaining the original result when destination partially overlaps source.
void Normalise4_4884a0(const float* source, float* destination) {
    return math::WithPrecision([&]<class Real>() -> void {
#if defined(__i386__)
    const float zero = *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
    const float one = *reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface));
#else
    const float zero = 0.0f;
    const float one = 1.0f;
#endif
    const Real x = source[0];
    const Real y = source[1];
    const Real z = source[2];
    const Real w = source[3];

    volatile float squared_slot =
        static_cast<float>(x * x + y * y + z * z + w * w);
    const float squared = squared_slot;

    // The root receives the stored binary32 sum and retains the selected width.
    const Real length =
        static_cast<Real>(::nfs::math::SquareRootRaw(squared));

    Real factor;
    if (length == zero) {
        factor = zero;
    } else {
        factor = one / length;
    }

    destination[0] = static_cast<float>(factor * source[0]);
    destination[1] = static_cast<float>(factor * source[1]);
    destination[2] = static_cast<float>(factor * source[2]);
    destination[3] = static_cast<float>(factor * source[3]);
    });
}
} // namespace nfs::attrib
