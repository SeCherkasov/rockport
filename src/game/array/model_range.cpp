#include "game/array/model_range.h"
#include "game/math/precision_arithmetic.h"

namespace nfs::array {
void RemoveModelsWithinRange(const float* point, float radius, ModelRangeRegistry& registry) {
    const float square = math::StoreCalculation32(math::Calculation(radius) * radius);
    void** cursor = registry.Begin();
    while (cursor != registry.End()) {
        void* const item = *cursor++;
        if (!registry.CanRemove(item)) continue;
        float frame[16];
        registry.Frame(item, frame);
        const bool inside = math::WithPrecision([&]<class Real>() {
            auto squared = [&](unsigned i) {
                const auto diff = math::RoundCalculation<Real>(math::Calculation(point[i]) - frame[12+i]);
                return math::RoundCalculation<Real>(diff * diff);
            };
            const auto xy = math::RoundCalculation<Real>(squared(0) + squared(1));
            return math::RoundCalculation<Real>(xy + squared(2)) < square;
        });
        if (inside) {
            registry.Deactivate(item);
            registry.Remove(item);
        }
    }
}
}
