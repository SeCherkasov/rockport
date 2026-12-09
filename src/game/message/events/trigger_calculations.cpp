#include "game/message/events/trigger_calculations.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/matrices/matrix.h"
#include "game/math/precision_arithmetic.h"
#include <algorithm>

namespace nfs::message {
void* DrawTrigger(const TriggerChoice (&choices)[4], unsigned multiplier, unsigned& seed) {
    const unsigned product = multiplier * seed;
    seed = product & 0xffff;
    const float chance = float((product >> 8) & 0xffff) * 100 * 0x1p-16f;
    return math::WithPrecision([&]<class Real>() -> void* {
        const auto second = math::RoundCalculation<Real>(double(choices[0].weight) + choices[1].weight);
        const auto third = math::StoreCalculation32(math::RoundCalculation<Real>(second + choices[2].weight));
        if (chance <= choices[0].weight) return choices[0].target;
        if (chance <= math::StoreCalculation32(second)) return choices[1].target;
        if (chance <= third) return choices[2].target;
        if (math::RoundCalculation<Real>(double(third) + choices[3].weight) >= chance) return choices[3].target;
        return nullptr;
    });
}

bool SpeedTriggers(const float* velocity, float threshold, bool below) {
    const float squared = math::WithPrecision([&]<class Real>() {
        auto term = [&](unsigned i) { return math::RoundCalculation<Real>(double(velocity[i]) * velocity[i]); };
        return math::StoreCalculation32(math::RoundCalculation<Real>(math::RoundCalculation<Real>(term(0) + term(1)) + term(2)));
    });
    const auto speed = math::SquareRootRaw(squared);
    return below ? speed < threshold : speed > threshold;
}
void ApplyPursuitBreakerSpeed(PursuitSpeedTarget& target, bool active, const volatile float& factor) {
    if (!active) {
        target.SetSpeed(0);
        return;
    }
    const double speed = target.BodySpeed();
    target.SetSpeed(math::WithPrecision([&]<class Real>() {
        return math::StoreCalculation32(math::RoundCalculation<Real>(speed * factor));
    }));
}

void PublishEmergencyVector(EmergencyBody& body, const float* input, bool push,
                            const TriggerOrientation* orientation) {
    float vector[] = {input[0], input[1], input[2]};
    if (push) {
        body.Push(vector);
    } else if (orientation) {
        const auto& forward = orientation->forward;
        const auto& side = orientation->side;
        float basis[16] = {forward[0], forward[1], forward[2], 0,
                           0, 1, 0, 0, side[0], side[1], side[2], 0, 0, 0, 0, 1};
        if (orientation->deriveUp) {
            math::WithPrecision([&]<class Real>() {
                for (unsigned i = 0; i < 3; ++i) {
                    const unsigned first = (i + 1) % 3, second = (i + 2) % 3;
                    const auto a = math::RoundCalculation<Real>(double(side[first]) * forward[second]);
                    const auto b = math::RoundCalculation<Real>(double(side[second]) * forward[first]);
                    basis[4+i] = math::StoreCalculation32(math::RoundCalculation<Real>(a-b));
                }
            });
        }
        float rotated[3];
        math::TransformVector_401670(vector, basis, rotated);
        std::copy_n(rotated, 3, vector);
    }
    const double speed = body.Speed();
    math::WithPrecision([&]<class Real>() {
        for (float& value : vector)
            value = math::StoreCalculation32(math::RoundCalculation<Real>(value * speed));
    });
    body.Publish(vector);
}

void NotifyAreaTargets(const float* center, float radius, AreaStimulusTargets& targets) {
    const float origin[] = {center[0],center[1],center[2]};
    const float reach = math::StoreCalculation32(double(radius) * radius);
    for (unsigned i = 0; i < targets.Count(); ++i) {
        void* object = targets.Object(i);
        void* answer = targets.Answer(object);
        if (!answer) continue;
        float matrix[16];
        targets.Matrix(object, matrix);
        if (math::WithPrecision([&]<class Real>() {
            auto term = [&](unsigned j) {
                const auto d = math::RoundCalculation<Real>(double(matrix[12+j]) - origin[j]);
                return math::RoundCalculation<Real>(d * d);
            };
            return math::RoundCalculation<Real>(math::RoundCalculation<Real>(term(2)+term(0))+term(1)) < reach;
        })) targets.Notify(answer);
    }
}
}
