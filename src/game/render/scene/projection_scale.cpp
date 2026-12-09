#include "game/render/scene/projection_scale.h"
#include "game/math/scalar/sine.h"
namespace nfs::render {
math::Calculation HalfWidthOverTangent(unsigned angle, int screenWidth) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        const int half = static_cast<unsigned short>(angle) >> 1;
        volatile float sine = static_cast<float>(math::SineOfPackedAngle(static_cast<unsigned short>(half)));
        const Real ratio = Real(sine) / Real(math::CosineOfPackedAngle(static_cast<unsigned>(half)));
        if (ratio == 0)
            return 10;
        return Real(screenWidth >> 1) / ratio;
    });
}
} // namespace nfs::render
