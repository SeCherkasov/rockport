#pragma once
#include <cstddef>
#include <cstdint>

namespace nfs::platform::perf {
struct FrameContext;
// Capture accepts bounded joined snapshots, never live worker-owned storage.
inline constexpr unsigned PoolParticipantLimit = 8;
// Fixed per-participant storage. CPU samples include their clock edges; the
// empty clock-pair probe is reported separately, never subtracted as exact cost.
struct alignas(8) PoolJobCpu {
    std::uint64_t total = 0, maximum = 0, clockPair = 0;
    unsigned samples = 0, failures = 0;
};
static_assert(sizeof(PoolJobCpu) == 32 && alignof(PoolJobCpu) == 8);
static_assert(offsetof(PoolJobCpu, total) == 0 && offsetof(PoolJobCpu, maximum) == 8);
static_assert(offsetof(PoolJobCpu, clockPair) == 16 && offsetof(PoolJobCpu, samples) == 24);
static_assert(offsetof(PoolJobCpu, failures) == 28);
// Legacy snapshot: participants must point to exactly three valid slots.
void RecordPoolJobCpu(const FrameContext& frame, const PoolJobCpu* participants);
// Called once on the submitting thread after all participants join, including
// cancellation. Arrays contain participantCount entries; callerIndex identifies
// the submitting participant. CPU data may be null if it was not collected.
void RecordPoolGroup(const FrameContext& frame, unsigned jobs, std::uint64_t elapsed,
                     std::uint64_t wait, unsigned participantCount, unsigned callerIndex,
                     const unsigned* completed, const std::uint64_t* occupied,
                     const PoolJobCpu* cpu, bool cancelled);
// Stage indices match preparation_timings::Stage: Model, Sort, Draw.
void RecordScene(unsigned stage, std::uint64_t inclusive, std::uint64_t exclusive,
                 std::uint64_t visited, std::uint64_t emitted, std::uint64_t frequency);
}
