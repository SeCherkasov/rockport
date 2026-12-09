#include "game/math/calculation.h"
#include "game/math/transforms/transform.h"

namespace nfs::math {
namespace {
using RawWord = unsigned __attribute__((may_alias));

// Each column has its own native addition order. Keep the ordered x87 loads,
// peak depth two and FSTP32 here; buffering and publication belong to Matrix4.
template<class Real>
void MultiplyRow(const float* left, const Matrix4& right, float* output) {
#if defined(__x86_64__)
    const volatile float* r = &right.rows[0][0];
    const volatile float* l = left;
    for (unsigned column = 0; column != 4; ++column) {
        Real value;
        if (column == 0 || column == 3) {
            value = Real(r[12 + column]) * l[3];
            value += Real(r[4 + column]) * l[1];
        } else {
            value = Real(l[0]) * r[column];
            value += Real(l[3]) * r[12 + column];
        }
        value += Real(r[8 + column]) * l[2];
        value += column == 0 || column == 3
            ? Real(l[0]) * r[column]
            : Real(l[1]) * r[4 + column];
        output[column] = static_cast<float>(value);
    }
#else
    __asm__ volatile(
        "flds 0x30(%[right])\n\t"
        "fmuls 0xc(%[left])\n\t"
        "flds 0x10(%[right])\n\t"
        "fmuls 0x4(%[left])\n\t"
        "faddp %%st,%%st(1)\n\t"
        "flds 0x20(%[right])\n\t"
        "fmuls 0x8(%[left])\n\t"
        "faddp %%st,%%st(1)\n\t"
        "flds (%[left])\n\t"
        "fmuls (%[right])\n\t"
        "faddp %%st,%%st(1)\n\t"
        "fstps (%[out])\n\t"
        "flds (%[left])\n\t"
        "fmuls 0x4(%[right])\n\t"
        "flds 0xc(%[left])\n\t"
        "fmuls 0x34(%[right])\n\t"
        "faddp %%st,%%st(1)\n\t"
        "flds 0x24(%[right])\n\t"
        "fmuls 0x8(%[left])\n\t"
        "faddp %%st,%%st(1)\n\t"
        "flds 0x4(%[left])\n\t"
        "fmuls 0x14(%[right])\n\t"
        "faddp %%st,%%st(1)\n\t"
        "fstps 0x4(%[out])\n\t"
        "flds 0x8(%[right])\n\t"
        "fmuls (%[left])\n\t"
        "flds 0xc(%[left])\n\t"
        "fmuls 0x38(%[right])\n\t"
        "faddp %%st,%%st(1)\n\t"
        "flds 0x28(%[right])\n\t"
        "fmuls 0x8(%[left])\n\t"
        "faddp %%st,%%st(1)\n\t"
        "flds 0x4(%[left])\n\t"
        "fmuls 0x18(%[right])\n\t"
        "faddp %%st,%%st(1)\n\t"
        "fstps 0x8(%[out])\n\t"
        "flds 0x3c(%[right])\n\t"
        "fmuls 0xc(%[left])\n\t"
        "flds 0x1c(%[right])\n\t"
        "fmuls 0x4(%[left])\n\t"
        "faddp %%st,%%st(1)\n\t"
        "flds 0x2c(%[right])\n\t"
        "fmuls 0x8(%[left])\n\t"
        "faddp %%st,%%st(1)\n\t"
        "flds (%[left])\n\t"
        "fmuls 0xc(%[right])\n\t"
        "faddp %%st,%%st(1)\n\t"
        "fstps 0xc(%[out])\n\t"
        : : [left] "r"(left), [right] "r"(&right), [out] "r"(output)
        : "st", "st(1)", "memory");
#endif
}
}  // namespace

__attribute__((optimize("no-tree-loop-distribute-patterns")))
void Matrix4::TransposeTo(Matrix4& result) const {
    const auto* input = reinterpret_cast<const volatile RawWord*>(this);
    auto* output = reinterpret_cast<volatile RawWord*>(&result);
    RawWord staged[16];
    if (this == &result) {
        for (unsigned i = 0; i < 16; ++i) staged[i] = input[i];
        input = staged;
    }
    for (unsigned row = 0; row < 4; ++row) {
        for (unsigned column = 0; column < 4; ++column) {
            output[row * 4 + column] = input[column * 4 + row];
        }
    }
}

void Matrix4::Multiply(const Matrix4& right, Matrix4& result) const {
    const void* leftCell = this;
    const void* rightCell = &right;
    void* resultCell = &result;
    MultiplyArguments(leftCell, rightCell, resultCell);
}

void Matrix4::MultiplyArguments(const void* const& left,
                                 const void* const& right,
                                 void* const& result) {
    const auto* first = static_cast<const Matrix4*>(
        static_cast<const void* const volatile&>(left));
    const auto* second = static_cast<const Matrix4*>(
        static_cast<const void* const volatile&>(right));
    Matrix4 staged;
    WithPrecision([&]<class Real> {
        for (unsigned row = 0; row < 4; ++row) {
            MultiplyRow<Real>(first->rows[row], *second, staged.rows[row]);
        }
    });
    // Native 5cabb0 only captures the destination after all sixteen FSTP32s.
    auto* output = static_cast<volatile RawWord*>(
        static_cast<void* const volatile&>(result));
    const auto* words = reinterpret_cast<const volatile RawWord*>(&staged);
    for (unsigned i = 0; i < 16; ++i) output[i] = words[i];
}

}  // namespace nfs::math
