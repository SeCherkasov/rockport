#include "game/ai/pursuit/formation_timing.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/scalar/scalar_math.h"
#include <bit>
#include <cstring>

namespace nfs::ai::formation {
void AdvanceFormationTiming(FormationTimingState state, FormationProgress& progress,
                            const volatile unsigned& elapsedWord, const FormationTimingServices& services) {
    math::WithPrecision([&]<class Real>() {
        void* const level = services.level(services.context);
        const float* const limit = services.circleLimit(services.context, level);
        volatile float threshold = static_cast<float>(static_cast<Real>(*limit) * 0x1.1c71c8p-2f);
        if (state.thresholdOverride != 0) {
            threshold = __builtin_bit_cast(float, 0x420ae38fu);
        }

        const Real zero = 0.0f;
        if (state.elapsed >= zero) {
            if (services.duration(services.context) > state.elapsed && state.primaryGate == 0 &&
                state.secondaryGate == 0) {
                state.elapsed = static_cast<float>(
                    static_cast<Real>(std::bit_cast<float>(static_cast<unsigned>(elapsedWord))) +
                    state.elapsed);
                return;
            }
        }

        if (level != nullptr) {
            const math::Calculation speed = services.speed(services.context);
            if (speed < threshold && progress.holding > 0 && state.primaryGate == 0 &&
                state.groundSupport != 0 && state.secondaryGate == 0) {
                const float* const outer = services.outer(services.context, level);
                const int* const inner = services.inner(services.context, level);
                const int* const most = services.count(services.context, level);
                const math::Calculation innerWide = *inner;
                const unsigned outerWord = std::bit_cast<unsigned>(*outer);
                const int count = *most;
                const volatile float innerValue = innerWide;
                const unsigned char formed = services.circle(services.context, innerValue, outerWord, count);
                state.circleAssigned = formed;
                if (formed == 0 || state.supportState != 2 || state.heavySupport == nullptr) {
                    return;
                }
                services.dismissSupport(services.context);
                return;
            }
        }

        if (state.primaryGate == 0 && (state.elapsed >= zero || state.circleAssigned != 0)) {
            state.tightening = 0.0f;
            state.elapsed = -1.0f;
            state.circleAssigned = 0;
            services.resetChase(services.context);
            return;
        }
        if (services.tighteningEnabled(services.context) == 0 || progress.nearby == 0 ||
            state.circleAssigned != 0 || state.primaryGate != 0 || state.secondaryGate != 0) {
            state.tightening = 0.0f;
            return;
        }
        {
            volatile float average = static_cast<float>(
                static_cast<Real>(math::Calculation(progress.sum) / math::Calculation(progress.nearby)));
            const Real pace = services.pace(services.context) * 4.0f;
            const Real factor =
                math::LargerThenCapped(static_cast<float>((pace + pace - average) / pace), -1.0f, 1.0f);
            const Real grown =
                factor * std::bit_cast<float>(static_cast<unsigned>(elapsedWord)) + state.tightening;
            state.tightening = static_cast<float>(grown);
            if (grown < zero) {
                state.tightening = 0.0f;
            }
            if (!(services.tighteningLimit(services.context) <= state.tightening)) {
                return;
            }
            if (progress.nearby < services.requiredCount(services.context)) {
                state.tightening =
                    static_cast<float>(services.tighteningLimit(services.context) - 0x1.47ae14p-7f);
                return;
            }
            state.elapsed = 0.0f;
            services.finishFormation(services.context);
        }
    });
}

void RelativeFormationPosition(const float* position, const float* target, float* output) {
    math::WithPrecision([&]<class Real>() {
        auto* words = reinterpret_cast<volatile unsigned*>(output);
        const auto* source = reinterpret_cast<const volatile unsigned*>(position);
        words[0] = source[0];
        const math::Calculation first = output[0];
        words[1] = source[1];
        words[2] = source[2];
        const volatile float x = static_cast<Real>(first - target[0]);
        output[0] = x;
        for (unsigned axis = 1; axis != 3; ++axis) {
            const volatile float value = Real(output[axis]) - target[axis];
            output[axis] = value;
        }
    });
}

bool AccumulateNearbyFormation(const float* position, const float* mark, volatile float& sum) {
    return math::WithPrecision([&]<class Real>() {
        const Real z = Real(position[2]) - mark[2];
        const Real x = Real(position[0]) - mark[0];
        const volatile float flat = x * x + z * z;
        const math::Calculation distance = math::SquareRootRaw(flat);
        if (distance < 4.0f) {
            const Real total = static_cast<Real>(distance + static_cast<float>(sum));
            sum = static_cast<float>(total);
            return true;
        }
        return false;
    });
}

void UnformedFormationSpot(unsigned index, float* output) {
    math::WithPrecision([&]<class Real>() {
        const int signedIndex = std::bit_cast<int>(index);
        const int row = signedIndex / 6;
        const int side = 1 - 2 * (signedIndex % 2);
        const int column = (signedIndex / 2 + 1) % 3 - 1;
        const volatile float x = Real(column) * Real(3.5f);
        // FILD keeps the complete integer until the first arithmetic operation.
        const Real rowDistance = static_cast<Real>(math::Calculation(row) * 5.0f);
        const Real back = (rowDistance + Real(25)) * Real(side);
        const volatile float z = back;
        output[0] = x;
        output[1] = 0;
        output[2] = z;
    });
}

void FormationTimingOwner::Advance(FormationProgress& progress, const volatile unsigned& elapsedWord,
                                   const FormationTimingServices& services) {
    AdvanceFormationTiming({elapsed, tightening, circleAssigned, primaryGate, secondaryGate, groundSupport,
                            thresholdOverride, supportState, heavySupport},
                           progress, elapsedWord, services);
}

void PursuitFormationConsumer::Update(std::span<const FormationCandidate* const> candidates,
                                      AssignmentInput& input, unsigned limit,
                                      const AssignmentPublication& publication,
                                      const FormationObservation& observation,
                                      const volatile unsigned& elapsedWord,
                                      const FormationTimingServices& services) {
    plan_.Spots().clear();
    plan_.Select(candidates, input.places, limit);
    input.spots = plan_.Spots();
    input.mode = 1;
    if (!input.places.empty() && !input.spots.empty())
        plan_.Assign(input, publication);
    const Point* const matchedPlaces = input.places.data();
    observation.updateUnformed(observation.context);
    progress_.holding = 0;
    progress_.nearby = 0;
    progress_.sum = 0;
    void* const* cursor = input.cops.data();
    for (std::size_t index = 0; cursor != input.cops.data() + input.cops.size(); ++cursor, ++index) {
        void* const cop = *cursor;
        if (!observation.inFormation(observation.context, cop)) {
            observation.nearSpot(observation.context, cop, false);
            continue;
        }
        ++progress_.holding;
        const float* position = observation.position(observation.context, cop);
        const bool near = AccumulateNearbyFormation(position, &matchedPlaces[index].x, progress_.sum);
        observation.nearSpot(observation.context, cop, near);
        if (near)
            ++progress_.nearby;
    }
    timing.Advance(progress_, elapsedWord, services);
}

void PursuitFormationConsumer::AssignUnformed(AssignmentInput& input, unsigned goal,
                                              const AssignmentPublication& publication) {
    unformed_.clear();
    unformed_.reserve(input.cops.size());
    for (std::size_t index = 0; index != input.cops.size(); ++index) {
        Spot spot{};
        UnformedFormationSpot(static_cast<unsigned>(index), &spot.x);
        spot.goal = goal;
        unformed_.push_back(spot);
    }
    input.spots = unformed_;
    input.mode = 0;
    plan_.Assign(input, publication);
}
} // namespace nfs::ai::formation
