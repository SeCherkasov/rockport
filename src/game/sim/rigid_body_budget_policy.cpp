#include "game/sim/rigid_body_budget.h"
#include "game/math/calculation.h"
#include <bit>
#include <cstdint>

namespace nfs::sim {
unsigned RigidBodyBudget::CanSpawnFrom(RigidBodyBudgetSource& source, const float* position,
                                       unsigned char highPriority) {
    const unsigned limit = highPriority != 0 ? 64u : 52u;
    if (source.RigidBodyCount() > limit) {
        void* farthest = nullptr;
        float distance = 0.0f;
        math::WithPrecision([&]<class Real>() {
            for (std::size_t index = 0; index != source.CandidateCount(); ++index) {
                RigidBodyBudgetCandidate candidate;
                if (!source.ReadDistanceCandidate(index, candidate))
                    continue;
                const Real dx = static_cast<Real>(candidate.position[0]) - position[0];
                const Real dy = static_cast<Real>(candidate.position[1]) - position[1];
                const Real dz = static_cast<Real>(candidate.position[2]) - position[2];
                const Real squared = (dz * dz + dy * dy) + dx * dx;
                if (squared > distance) {
                    volatile float rounded = squared;
                    distance = rounded;
                    farthest = candidate.body;
                }
            }
        });
        if (farthest != nullptr)
            source.ReleaseCandidate(farthest);
    }
    // The release callback, including its count changes, precedes this read.
    return source.RigidBodyCount() < limit ? 1u : 0u;
}

bool RigidBodyBudget::ShedUnderLimit(RigidBodyBudgetSource& source, unsigned char highPriority) {
    const unsigned limit = highPriority != 0 ? 96u : 72u;
    auto allowance = std::bit_cast<std::int32_t>(source.SmackableCount() - 72u);
    if (allowance >= 0) {
        for (std::size_t index = 0; index != source.CandidateCount(); ++index) {
            if (allowance < 0)
                break;
            if (void* body = source.ReadSheddingCandidate(index)) {
                source.ReleaseCandidate(body);
                --allowance;
            }
        }
    }
    return source.SmackableCount() < limit;
}
} // namespace nfs::sim
