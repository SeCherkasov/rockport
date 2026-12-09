#if defined(__i386__)
#include "game/anim/skeleton/skeleton_pose.h"
#include "core/hook.h"
#include <cstddef>

namespace nfs::anim {

// F = original S - 16. The two products are rounded only in these actual
// native words; output may alias them and later stages must reread them.
struct SkeletonPose::RotationScratch {
    volatile unsigned unused0, unused1;
    volatile float negativeCross;
    volatile float parallel;
};

namespace {

struct WidePlanarProducts {
    long double xTimesW;
    long double yTimesW;
};

// Two wide products remain live while two other products round to m32.
// A single seed fragment pins both the operand order and the actual stores;
// splitting these into C++ float locals would introduce private mirrors.
__attribute__((always_inline)) inline
WidePlanarProducts SeedProducts(const volatile float* left,
                               const volatile float* sample,
                               volatile float& negativeCross,
                               volatile float& parallel) {
    WidePlanarProducts products;
    asm volatile(
        "flds 0(%[left])\n\t"
        "fmuls 12(%[sample])\n\t"
        "flds 4(%[sample])\n\t"
        "fmuls 12(%[left])\n\t"
        "flds 4(%[sample])\n\t"
        "fmuls 0(%[left])\n\t"
        "fchs\n\t"
        "fstps %[cross]\n\t"
        "flds 12(%[left])\n\t"
        "fmuls 12(%[sample])\n\t"
        "fstps %[parallel]\n\t"
        : "=t"(products.yTimesW), "=u"(products.xTimesW),
          [cross] "=m"(negativeCross), [parallel] "=m"(parallel)
        : [left] "r"(left), [sample] "r"(sample) : "st(2)", "memory");
    return products;
}

// x = A*right.w - B*right.z; y = B*right.w + A*right.z.
// right is read again AFTER publishing x, even when it aliases output.
__attribute__((always_inline)) inline
void PublishXY(volatile float* output, const volatile float* right,
               const WidePlanarProducts& products) {
    asm volatile(
        "fld %%st(1)\n\t"
        "fmuls 12(%[right])\n\t"
        "fld %%st(1)\n\t"
        "fmuls 8(%[right])\n\t"
        "fsubrp %%st,%%st(1)\n\t"
        "fstps 0(%[out])\n\t"
        "fmuls 12(%[right])\n\t"
        "fxch %%st(1)\n\t"
        "fmuls 8(%[right])\n\t"
        "faddp %%st,%%st(1)\n\t"
        "fstps 4(%[out])\n\t"
        : : "t"(products.yTimesW), "u"(products.xTimesW),
            [right] "r"(right), [out] "r"(output)
        : "st", "st(1)", "st(2)", "st(3)", "memory");
}

// z = D*right.z + C*right.w; w = D*right.w - C*right.z.
// Both m32 scratch products and right words are reloaded after preceding
// output writes. Their alias/read order is part of the composition.
__attribute__((always_inline)) inline
void PublishZW(volatile float* output, const volatile float* right,
               const volatile float& negativeCross,
               const volatile float& parallel) {
    asm volatile(
        "flds %[parallel]\n\t"
        "fmuls 8(%[right])\n\t"
        "flds %[cross]\n\t"
        "fmuls 12(%[right])\n\t"
        "faddp %%st,%%st(1)\n\t"
        "fstps 8(%[out])\n\t"
        "flds %[parallel]\n\t"
        "fmuls 12(%[right])\n\t"
        "flds %[cross]\n\t"
        "fmuls 8(%[right])\n\t"
        "fsubrp %%st,%%st(1)\n\t"
        "fstps 12(%[out])\n\t"
        : : [parallel] "m"(parallel), [cross] "m"(negativeCross),
            [right] "r"(right), [out] "r"(output)
        : "st", "st(1)", "memory");
}

}  // namespace

__attribute__((noipa, force_align_arg_pointer))
void SkeletonPose::ComposeRotationFrame(float* output, const float* left,
                                        const float* right,
                                        const float* sample,
                                        RotationScratch* scratch) {
    static_assert(offsetof(RotationScratch, negativeCross) == 8);
    static_assert(offsetof(RotationScratch, parallel) == 12);
    const WidePlanarProducts products = SeedProducts(
        left, sample, scratch->negativeCross, scratch->parallel);
    PublishXY(output, right, products);
    PublishZW(output, right, scratch->negativeCross, scratch->parallel);
}

// Typed callers supply meaningful output/left/right/sample arguments; this
// small ABI adapter transports them to the established register boundary.
void SkeletonPose::ComposeRotation(float* output, const float* left,
                                   const float* right, const float* sample) {
    asm volatile("call %P[entry]\n\t"
        : : "c"(output), "S"(left), "a"(right), "d"(sample),
            [entry] "i"(&SkeletonPose::ComposeRotationRegisters)
        : "memory", "cc", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
}

__attribute__((naked)) void SkeletonPose::ComposeRotationRegisters() {
    asm volatile(
        "sub $16,%%esp\n\t"
        ".cfi_adjust_cfa_offset 16\n\t"
        // Additional homes are below the complete original scratch frame.
        // They restore the four physical pointer replies after the helper.
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-36\n\t"
        "lea 16(%%esp),%%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push 20(%%esp)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $20,%%esp\n\t"
        ".cfi_adjust_cfa_offset -20\n\t"
        "pop %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\t"
        "pop %%edx\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "pop %%ecx\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "pop %%eax\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "add $16,%%esp\n\t"
        ".cfi_adjust_cfa_offset -16\n\t"
        "ret\n\t"
        : : [body] "i"(&SkeletonPose::ComposeRotationFrame) : "memory");
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x00497a90, nfs::anim::SkeletonPose::ComposeRotationRegisters);
NFS_DIAGNOSTIC_CODE(0x00497a90, nfs::anim::SkeletonPose::ComposeRotationRegisters);

#else
#include <bit>
#include <cmath>
#include <cstdint>

#include "game/anim/skeleton/skeleton_pose.h"
#include "game/math/precision_arithmetic.h"

namespace nfs::anim {
namespace {
using math::Calculation;
Calculation PropagateNaN(Calculation a, Calculation b) {
    if (!std::isnan(a)) return b;
    if (!std::isnan(b)) return a;
    const auto pa = std::bit_cast<std::uint64_t>(a) & 0x000fffffffffffffull;
    const auto pb = std::bit_cast<std::uint64_t>(b) & 0x000fffffffffffffull;
    return pa >= pb ? a : b;
}
template <class Real>
Calculation Product(Calculation first, float second) {
    const unsigned bits = std::bit_cast<unsigned>(second);
    const bool signalling = (bits & 0x7f800000u) == 0x7f800000u && (bits & 0x007fffffu) &&
                            !(bits & 0x00400000u);
    if (std::isnan(first) && signalling) return first;
    const Calculation wide = second;
    if (std::isnan(first) || std::isnan(wide)) return PropagateNaN(first, wide);
    return math::RoundCalculation<Real>(first * wide);
}
template <class Real, bool Subtract>
Calculation Sum(Calculation first, Calculation second) {
    if (std::isnan(first) || std::isnan(second)) return PropagateNaN(first, second);
    return math::RoundCalculation<Real>(Subtract ? first - second : first + second);
}
}  // namespace

void SkeletonPose::ComposeRotation(float* output, const float* left, const float* right,
                                   const float* sample) {
    math::WithPrecision([&]<class Real> {
        const volatile float* a = left;
        const volatile float* b = right;
        const volatile float* c = sample;
        volatile float* out = output;
        const math::Calculation first = Product<Real>(math::Calculation(a[0]), c[3]);
        const math::Calculation second = Product<Real>(math::Calculation(c[1]), a[3]);
        const math::Calculation crossProduct =
            Product<Real>(math::Calculation(c[1]), a[0]);
        volatile float cross = -crossProduct;
        volatile float parallel = Product<Real>(math::Calculation(a[3]), c[3]);
        const math::Calculation xFirst = Product<Real>(first, b[3]);
        const math::Calculation xSecond = Product<Real>(second, b[2]);
        out[0] = Sum<Real, true>(xFirst, xSecond);
        const math::Calculation yFirst = Product<Real>(second, b[3]);
        const math::Calculation ySecond = Product<Real>(first, b[2]);
        out[1] = Sum<Real, false>(yFirst, ySecond);
        const math::Calculation zFirst = Product<Real>(math::Calculation(parallel), b[2]);
        const math::Calculation zSecond = Product<Real>(math::Calculation(cross), b[3]);
        out[2] = Sum<Real, false>(zFirst, zSecond);
        const math::Calculation wFirst = Product<Real>(math::Calculation(parallel), b[3]);
        const math::Calculation wSecond = Product<Real>(math::Calculation(cross), b[2]);
        out[3] = Sum<Real, true>(wFirst, wSecond);
    });
}
}  // namespace nfs::anim
#endif
