#pragma once
#include <cstdint>
#include <cstddef>

namespace nfs::platform::perf {
// Shared by MS-layout game units and GNU-layout native backend units.
// Explicit alignment and tail word keep the ABI independent of -mms-bitfields.
struct alignas(8) FrameContext {
    std::uint64_t frame = 0;
    std::uint32_t renderStamp = 0, profile = 0, flowState = 0;
    std::uint32_t reserved = 0;
};
static_assert(sizeof(FrameContext) == 24 && alignof(FrameContext) == 8);
static_assert(offsetof(FrameContext, frame) == 0 && offsetof(FrameContext, renderStamp) == 8);
static_assert(offsetof(FrameContext, profile) == 12 && offsetof(FrameContext, flowState) == 16);
static_assert(offsetof(FrameContext, reserved) == 20);
enum class Pass : std::uint32_t {
    Unknown, Scene, Shadow, Reflection, RearView, Frontend,
    Luminance, Postprocess, Transfer, Present
};
enum class Stage : unsigned {
    Input, SimulationGate, Yield, Scheduler, AnimationPolicy, Connections,
    Cameras, AnimationPublish, GameFlow, FrontendEvents, Audio, Resources,
    Track, Present, Finish, Count
};
const FrameContext& CurrentFrame();
// Only marked command-consumer threads adopt ordered worker context markers.
void BeginWorker();
void SetWorkerFrame(const FrameContext& frame);
void EndWorker();
// Ordered consumer checkpoint; keeps the current worker context alive.
void FlushWorker();
void BeginFrame(std::uint32_t renderStamp, std::uint32_t profile, std::uint32_t flowState);
void EndFrame(bool loading = false);
// Owner-thread tail flush before log shutdown or at a capture boundary.
void Flush();
std::uint64_t Timestamp();
class alignas(8) ScopeStage final {
    Stage stage_;
    std::uint32_t reserved_ = 0;
    std::uint64_t started_;
    std::uint64_t frame_ = 0, childrenAtStart_ = 0;
public:
    explicit ScopeStage(Stage stage);
    ~ScopeStage();
    void Finish();
    ScopeStage(const ScopeStage&) = delete;
    ScopeStage& operator=(const ScopeStage&) = delete;
};
static_assert(sizeof(ScopeStage) == 32 && alignof(ScopeStage) == 8);
enum class LeaseReason : unsigned { Acquired, Nested, UnmaskedFp, Busy, Count };
void RecordLease(LeaseReason reason);
void RecordQueue(const FrameContext& frame, unsigned drainReason, std::uint64_t ns);
// Separate bounded witness; does not alter the eight PERF_QUEUE reasons.
enum class BufferWaitSource : unsigned { CreateBufferMutex, CreateBufferDrain, UploadFallbackDrain, Count };
void RecordBufferWait(const FrameContext& frame, BufferWaitSource source,
                      std::int64_t beginSteadyNs, std::int64_t endSteadyNs);
void RecordBackpressure(const FrameContext& frame, std::uint64_t ns);
// Legacy three-slot snapshot. Scalable executors use RecordPoolGroup instead.
void RecordBatch(const FrameContext& frame, unsigned jobs, std::uint64_t elapsed,
                 std::uint64_t wait, const unsigned* completed,
                 const std::uint64_t* occupied);
}
