#include "game/ai/pursuit/formation_computation.h"
#include "game/math/calculation.h"
#include "game/math/legacy/rawmath.h"
#include <bit>
#include <cstring>

namespace nfs::ai::formation {
void AccumulateSpotDistance(const float* spot, const float* source, volatile float& total) {
    math::WithPrecision([&]<class Real>() {
        const Real x = Real(source[0]) - spot[0];
        const Real y = Real(source[1]) - spot[1];
        const Real z = Real(source[2]) - spot[2];
        const volatile float square = (z * z + y * y) + x * x;
        const math::Calculation root = math::SquareRootRaw(square);
        const Real sum = static_cast<Real>(root + static_cast<float>(total));
        total = static_cast<float>(sum);
    });
}

float WeightedAssignmentDepth(float depth) {
    return math::WithPrecision([&]<class Real>() {
        const volatile float result = Real(depth) * Real(0.25f);
        return static_cast<float>(result);
    });
}

float MeasureAssignmentDistance(const float* spot, const float* weightedCop) {
    return math::WithPrecision([&]<class Real>() {
        const Real weightedSpot = Real(spot[2]) * Real(0.25f);
        const Real x = Real(weightedCop[0]) - spot[0];
        const Real z = Real(weightedCop[2]) - weightedSpot;
        const volatile float square = z * z + x * x;
        const volatile float result = math::SquareRootRaw(square);
        return static_cast<float>(result);
    });
}

void PublishAssignment(void* cop, const Spot& spot, const volatile int& mode,
                       const AssignmentPublication& publication) {
    publication.direction(publication.context, cop, &spot.a);
    publication.position(publication.context, cop, &spot.x);
    const int currentMode = mode;
    publication.mode(publication.context, cop, currentMode);
    publication.goal(publication.context, cop, &spot.goal);
}

void FormationPlan::Select(std::span<const FormationCandidate* const> candidates,
                           std::span<const Point> sources, unsigned limit) {
    std::vector<const FormationCandidate*> remaining(candidates.begin(), candidates.end());
    while (spots_.size() < sources.size() && spots_.size() < limit) {
        std::size_t best = remaining.size();
        float bestTotal = 0;
        int priority = 0;
        for (std::size_t index = 0; index != remaining.size(); ++index) {
            const FormationCandidate* candidate = remaining[index];
            if (candidate == nullptr || (best != remaining.size() && candidate->priority > priority))
                continue;
            float position[3];
            std::memcpy(position, candidate->position, sizeof position);
            volatile float total = 0;
            for (const Point& source : sources)
                AccumulateSpotDistance(position, &source.x, total);
            // Less/equal/unordered replace the previous candidate. A better
            // priority alone does not bypass the total-distance comparison.
            if (best == remaining.size() || !(total > bestTotal)) {
                bestTotal = total;
                priority = remaining[index]->priority;
                best = index;
            }
        }
        if (best == remaining.size())
            return;
        const FormationCandidate& candidate = *remaining[best];
        Spot spot;
        std::memcpy(&spot.x, candidate.position, sizeof candidate.position);
        std::memcpy(&spot.a, candidate.direction, sizeof candidate.direction);
        spot.goal = candidate.goal;
        spots_.push_back(spot);
        remaining[best] = nullptr;
    }
}

void FormationPlan::Assign(AssignmentInput& input, const AssignmentPublication& publication) {
    const int copCount = static_cast<int>(input.places.size());
    const int spotCount = static_cast<int>(input.spots.size());
    distances_.clear();
    maxima_.clear();
    distances_.reserve(static_cast<unsigned>(copCount) * static_cast<unsigned>(spotCount));
    maxima_.reserve(copCount);
    for (int row = 0; row < copCount; ++row) {
        const Point source = input.places[row];
        const float weighted[3] = {source.x, source.y, WeightedAssignmentDepth(source.z)};
        float farthest = 0;
        for (int column = 0; column < spotCount; ++column) {
            const float distance = MeasureAssignmentDistance(&input.spots[column].x, weighted);
            distances_.push_back(distance);
            if (distance > farthest)
                farthest = distance;
        }
        maxima_.push_back(farthest);
    }
    unsigned rounds = static_cast<unsigned>(input.spots.size());
    do {
        int chosenRow = -1;
        float maximum = 0;
        for (int row = 0; row < copCount; ++row) {
            const float value = maxima_[row];
            if (value != -1.0f && value > maximum) {
                maximum = value;
                chosenRow = row;
            }
        }
        int chosenColumn = -1;
        if (chosenRow >= 0) {
            for (int column = 0; column < spotCount; ++column) {
                const float value = distances_[chosenRow * spotCount + column];
                if (value != -1.0f && maximum == value) {
                    chosenColumn = column;
                    break;
                }
            }
        }
        if (chosenColumn >= 0) {
            int chosenCop = -1;
            float nearest = 100000.0f;
            for (int row = 0; row < copCount; ++row) {
                const float distance = distances_[row * spotCount + chosenColumn];
                if (distance != -1.0f && std::bit_cast<unsigned>(maxima_[row]) != 0xbf800000u &&
                    distance < nearest) {
                    nearest = distance;
                    chosenCop = row;
                }
            }
            if (chosenCop >= 0) {
                const Spot* const spot = &input.spots[chosenColumn];
                if (static_cast<unsigned>(chosenCop) < input.cops.size()) {
                    void* const cop = input.cops[chosenCop];
                    PublishAssignment(cop, *spot, input.mode, publication);
                }
                maxima_[chosenCop] = -1.0f;
                for (int row = 0; row < copCount; ++row) {
                    distances_[row * spotCount + chosenColumn] = -1.0f;
                    if (maxima_[row] < 0.0f)
                        continue;
                    float refreshed = 0;
                    for (int column = 0; column < spotCount; ++column) {
                        const float value = distances_[row * spotCount + column];
                        if (value > refreshed)
                            refreshed = value;
                    }
                    maxima_[row] = refreshed;
                }
            }
        }
        --rounds;
    } while (static_cast<int>(rounds) > 0);
}

void FormationPlan::SelectAndAssign(std::span<const FormationCandidate* const> candidates,
                                    std::span<const Point> places, std::span<void* const> cops,
                                    unsigned limit, int mode, const AssignmentPublication& publication) {
    spots_.clear();
    Select(candidates, places, limit);
    AssignmentInput input{places, cops, spots_, mode};
    Assign(input, publication);
}
} // namespace nfs::ai::formation
