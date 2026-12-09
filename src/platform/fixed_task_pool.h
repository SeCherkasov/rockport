#pragma once

#include "platform/runtime_cleanup.h"
#include <type_traits>

namespace nfs::platform {

inline constexpr unsigned kMaxComputeParticipants = 8;
inline constexpr unsigned kMaxComputeGroups = 8;

// Independent borrowed-input/private-output work on one shared worker budget.
// Lifecycle methods belong to the constructing thread. A callback must not wait
// on another group or submit nested work. Dependencies are explicit owner Wait
// barriers; there is no implicit dependency graph or cross-owner helping.
class ComputeTaskGroup final {
    void* slot_ = nullptr;
    friend class FixedTaskBatch;
    void Acquire();
    void Release();
public:
    explicit ComputeTaskGroup(bool enabled = true);
    ~ComputeTaskGroup();
    explicit operator bool() const { return slot_ != nullptr; }
    // Owner-thread query. Capacity, not a promise that every participant executes a job.
    unsigned ParticipantCount() const;
    // False admits no work. Controls are captured at construction; unmasked
    // exception delivery, nesting and exhausted slots use the caller's fallback.
    bool Submit(unsigned count, void (*task)(void*, unsigned), void* context,
                unsigned claimWidth = 1);
    // Only helps this group. True means every admitted job completed.
    bool Wait();
    // Skips unclaimed work and joins all callbacks before returning. Idempotent.
    // Retains the reservation for reuse; Wait after Cancel returns false.
    void Cancel();
    // Required around preparation/publication when native unwind is possible:
    // native unwind does not run ordinary C++ destructors. Context/resources must
    // outlive this scope's cleanup, which cancels/joins before releasing the slot.
    template<class Operation>
    bool WithGroup(Operation&& operation) {
        if (!slot_) return operation();
        struct Invocation {
            ComputeTaskGroup* group;
            std::remove_reference_t<Operation>* operation;
            bool result = false;
        } call{this, &operation};
        RunWithRuntimeCleanup([](void* state) {
            auto& call = *static_cast<Invocation*>(state);
            call.result = (*call.operation)();
        }, [](void* state) {
            static_cast<Invocation*>(state)->group->Release();
        }, &call);
        return call.result;
    }
    ComputeTaskGroup(const ComputeTaskGroup&) = delete;
    ComputeTaskGroup& operator=(const ComputeTaskGroup&) = delete;
};

// Compatibility facade: the exclusive lease protects existing static scratch
// through preparation, Run and publication. Independent groups do not own it.
class FixedTaskBatch final {
    void* pool_ = nullptr;
    ComputeTaskGroup group_{false};
    void Release();
public:
    explicit FixedTaskBatch(bool enabled = true);
    ~FixedTaskBatch();
    explicit operator bool() const { return pool_ != nullptr && bool(group_); }
    unsigned ParticipantCount() const { return group_.ParticipantCount(); }
    // Existing consumers supply bounded counts (at most UINT_MAX - 8), a nonnull
    // task, and do not call Run recursively. Admission remains held across Runs.
    void Run(unsigned count, void (*task)(void*, unsigned), void* context,
             unsigned claimWidth = 1);
    template<class Operation>
    bool WithLease(Operation&& operation) {
        if (!pool_) return operation();
        struct Invocation {
            FixedTaskBatch* batch;
            std::remove_reference_t<Operation>* operation;
            bool result = false;
        } call{this, &operation};
        RunWithRuntimeCleanup([](void* state) {
            auto& call = *static_cast<Invocation*>(state);
            call.result = (*call.operation)();
        }, [](void* state) {
            static_cast<Invocation*>(state)->batch->Release();
        }, &call);
        return call.result;
    }
    FixedTaskBatch(const FixedTaskBatch&) = delete;
    FixedTaskBatch& operator=(const FixedTaskBatch&) = delete;
};

// After final rendering and before the Windows DLL enters process detach.
void FinishComputeWorkers();

void RecordCullBatch(unsigned sections, unsigned nodes, unsigned leaves,
                     unsigned fallbacks, bool parallel);

}  // namespace nfs::platform
