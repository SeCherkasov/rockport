#pragma once
#include <cstddef>

namespace nfs::sim {

struct RigidBodyBudgetCandidate {
    void* body;
    const float* position;
};

// Runtime services own their native registry and interface objects. Queries
// preserve the original eligibility checks; releases may change either count.
class RigidBodyBudgetSource {
public:
    virtual unsigned RigidBodyCount() const = 0;
    virtual unsigned SmackableCount() const = 0;
    virtual std::size_t CandidateCount() const = 0;
    virtual bool ReadDistanceCandidate(std::size_t index,
                                       RigidBodyBudgetCandidate& result) = 0;
    virtual void* ReadSheddingCandidate(std::size_t index) = 0;
    virtual void ReleaseCandidate(void* body) = 0;
    virtual ~RigidBodyBudgetSource() = default;
};

// Admission policy for the shared simulation rigid-body budget.
class RigidBodyBudget final {
public:
    static unsigned CanSpawnFrom(RigidBodyBudgetSource& source, const float* position,
                             unsigned char highPriority);
    static bool ShedUnderLimit(RigidBodyBudgetSource& source,
                              unsigned char highPriority);
#if defined(__i386__)
    // Returns the native full word 0 or 1; callers may use it as a predicate.
    static unsigned CanSpawn(const float* position, unsigned char highPriority)
        __attribute__((force_align_arg_pointer));
#endif
};

}  // namespace nfs::sim
