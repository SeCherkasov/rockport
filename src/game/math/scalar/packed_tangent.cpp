#if defined(__x86_64__)
#include "game/math/scalar/sine.h"
#include "game/math/precision_arithmetic.h"
namespace nfs::shape26 {
math::Calculation TangentOfPackedAngle(unsigned angle) {
    const float numerator=math::StoreCalculation32(math::SineOfPackedAngle(static_cast<unsigned short>(angle)));
    const math::Calculation denominator=math::CosineOfPackedAngle(angle);
    return math::WithPrecision([&]<class Real>() {
        return math::RoundCalculation<Real>(math::Calculation(numerator)/denominator);
    });
}
}
#endif
