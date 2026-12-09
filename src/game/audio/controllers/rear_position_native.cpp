#if defined(__x86_64__)
#include "game/audio/controllers/position_sound_native.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/vectors/vector_arithmetic.h"
#include <bit>
namespace nfs::audio {
void RearPositionSoundController::Update(PositionSoundEnvironment& env, const volatile unsigned& elapsedWord) {
    math::WithPrecision([&]<class Real> {
        auto R = [](math::Calculation x) { return math::RoundCalculation<Real>(x); };
        const volatile auto* state = owner->state;
        volatile float* rear = rearPoint;
        const float y = state->origin[1], z = state->origin[2];
        rear[0] = state->origin[0];
        rear[1] = math::StoreCalculation32(y);
        float amount = 2.0f;
        rear[2] = math::StoreCalculation32(z);
        auto* heldOwner = owner;
        state = heldOwner->state;
        const float direction[3] = {state->direction[0], state->direction[1], state->direction[2]};
        const int kind = *shape;
        if (kind != 0 && kind != 1) {
            const auto& listener = env.vectors.points[heldOwner->referenceIndex > 0 ? 1 : 0];
            const float reference[3] = {std::bit_cast<float>(listener.xBits), listener.y, 0};
            const float point[3] = {rear[0], rear[1], 0};
            const auto distance = R(math::Distance3(point, reference) - 1.0f);
            if (!(2.0 < distance)) amount = math::StoreCalculation32(distance);
        }
        const math::Calculation step = -math::Calculation(amount);
        const float productX = math::StoreCalculation32(R(math::Calculation(direction[0]) * step));
        const float productY = math::StoreCalculation32(R(math::Calculation(direction[1]) * step));
        const auto movedZ = R(step * direction[2]);
        const auto movedX = R(math::Calculation(productX) + rear[0]);
        const auto movedY = R(math::Calculation(productY) + rear[1]);
        rear[2] = math::StoreCalculation32(R(movedZ + rear[2]));
        rear[0] = math::StoreCalculation32(movedX);
        rear[1] = math::StoreCalculation32(movedY);
    });
    base.Update(env, elapsedWord);
}
} // namespace nfs::audio

#endif
