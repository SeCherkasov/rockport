#include "game/math/calculation.h"
#include "game/math/transforms/transform.h"
#include "core/original.h"
#if !defined(__x86_64__)
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::math {
namespace {
using AliasedFloat = float __attribute__((may_alias));

template<class Real>
Real Product(const volatile float& first, const volatile float& second) {
    const Real left = first;
    const float right = second;
    return left * right;
}

template<class Real>
float Rounded(Real value) {
    volatile float word = static_cast<float>(value);
    return word;
}

template<class Real>
Real Doubled(Real value) { return value + value; }

float UnitValue() {
#if defined(__x86_64__)
    // Shared unity at 0x0089096c.
    return 1.0f;
#else
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface));
#endif
}
}  // namespace

void Quaternion::Compose(const Quaternion& second, Quaternion& result) const {
    const float* firstCell = reinterpret_cast<const float*>(this);
    const float* secondCell = reinterpret_cast<const float*>(&second);
    float* resultCell = reinterpret_cast<float*>(&result);
    ComposeArguments(firstCell, secondCell, resultCell);
}

void Quaternion::ComposeArguments(const float* const& first,
                                  const float* const& second,
                                  float* const& result) {
    WithPrecision([&]<class Real> {
    // Native captures the second pointer first; components remain fresh reads.
    const auto* right = reinterpret_cast<const volatile Quaternion*>(
        static_cast<const float* const volatile&>(second));
    const auto* left = reinterpret_cast<const volatile Quaternion*>(
        static_cast<const float* const volatile&>(first));
    const Real x0 = Product<Real>(right->y, left->z);
    const Real x1 = x0 - Product<Real>(right->z, left->y);
    const Real x2 = x1 + Product<Real>(left->x, right->w);
    const float x = Rounded(x2 + Product<Real>(left->w, right->x));
    const Real y0 = Product<Real>(left->x, right->z);
    const Real y1 = y0 - Product<Real>(right->x, left->z);
    const Real y2 = y1 + Product<Real>(left->w, right->y);
    const float y = Rounded(y2 + Product<Real>(right->w, left->y));
    const Real z0 = Product<Real>(right->x, left->y);
    const Real z1 = z0 - Product<Real>(left->x, right->y);
    const Real z2 = z1 + Product<Real>(left->w, right->z);
    const float z = Rounded(z2 + Product<Real>(right->w, left->z));
    const Real w0 = Product<Real>(left->w, right->w);
    const Real w1 = w0 - Product<Real>(left->x, right->x);
    const Real w2 = w1 - Product<Real>(right->y, left->y);
    const Real lastProduct = Product<Real>(right->z, left->z);
    auto* output = reinterpret_cast<volatile Quaternion*>(
        static_cast<float* const volatile&>(result));
    output->x = x;
    const Real w = w2 - lastProduct;
    output->y = y;
    output->z = z;
    output->w = Rounded(w);
    });
}

void Quaternion::WriteAffine(Matrix4& result) const {
    const void* quaternionCell = this;
    void* resultCell = &result;
    WriteAffineArguments(quaternionCell, resultCell);
}

void Quaternion::WriteAffineArguments(const void*& quaternion,
                                      void* const& result) {
    WithPrecision([&]<class Real> {
    const auto* source = static_cast<const volatile Quaternion*>(
        static_cast<const void* const volatile&>(quaternion));
    const Real x = source->x;
    const Real xx = Doubled(x * x);
    const Real y = source->y;
    const Real yy = Doubled(y * y);
    const Real z = source->z;
    const Real zz = Doubled(z * z);
    const Real yx = Doubled(Product<Real>(source->y, source->x));
    const float zx = Rounded(Doubled(Product<Real>(source->z, source->x)));
    const float wx = Rounded(Doubled(Product<Real>(source->w, source->x)));
    const float zy = Rounded(Doubled(Product<Real>(source->z, source->y)));
    // 5ca963 uses the first pointer cell as a rounded float slot on i686.
    // The native ABI uses an owned binary32 slot at the same arithmetic point.
#if defined(__x86_64__)
    volatile float wy;
#else
    auto& wy = *reinterpret_cast<volatile AliasedFloat*>(&quaternion);
#endif
    wy = Doubled(Product<Real>(source->w, source->y));
    const Real wz = Doubled(Product<Real>(source->w, source->z));
    auto* output = static_cast<volatile Matrix4*>(
        static_cast<void* const volatile&>(result));
    output->rows[0][0] = UnitValue() - (zz + yy);
    output->rows[0][1] = wz + yx;
    output->rows[0][2] = static_cast<Real>(zx) - wy;
    output->rows[0][3] = 0.0f;
    output->rows[1][0] = yx - wz;
    output->rows[1][1] = UnitValue() - (zz + xx);
    output->rows[1][2] = static_cast<Real>(zy) + wx;
    output->rows[1][3] = 0.0f;
    output->rows[2][0] = static_cast<Real>(wy) + zx;
    output->rows[2][1] = static_cast<Real>(zy) - wx;
    output->rows[2][2] = UnitValue() - (yy + xx);
    output->rows[2][3] = 0.0f;
    output->rows[3][0] = 0.0f;
    output->rows[3][1] = 0.0f;
    output->rows[3][2] = 0.0f;
    output->rows[3][3] = 1.0f;
    });
}

}  // namespace nfs::math
