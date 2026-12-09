#include "game/ai/racing/acceleration_potential.h"
#include <bit>

namespace nfs::ai {
math::Calculation PotentialRaceNos(volatile RaceNosArguments& arguments, const RaceNosSource& source) {
    if (arguments.speed < 10.0f || arguments.speed >= source.speedLimit || 0.0f >= source.range ||
        0.0f >= source.ratio || source.engine == nullptr)
        return 0;

    math::WithPrecision([&]<class Real>() {
        // Preserve the two rounded operands stored at 0x890d68 and 0x890694.
        const Real scale = std::bit_cast<float>(0x3f2b851eu);
        const Real offset = std::bit_cast<float>(0x3ea8f5c3u);
        const bool shaped = (arguments.shape.bits & 255u) != 0;
        const Real first = Real(1) - (Real(arguments.skill) * scale + offset) * source.ratio;
        if (shaped) {
            arguments.shape.value = static_cast<float>(first);
        } else {
            const Real secondScale = std::bit_cast<float>(0xbe4cccccu);
            const Real second = Real(arguments.skill) * secondScale + Real(0.5);
            arguments.shape.value = static_cast<float>(second * (Real(1) - first));
        }
    });
    const auto available = source.engineCapacity(source.engine);
    if (available <= arguments.shape.value)
        return 0;
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        return (Real(available) - arguments.shape.value) * source.capacity;
    });
}
} // namespace nfs::ai
