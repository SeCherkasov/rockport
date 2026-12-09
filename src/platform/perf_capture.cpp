#include "platform/perf_capture.h"
#include "platform/perf_scene_capture.h"
#include "game/ai/pursuit/pursuit_perf.h"
#include "platform/clock.h"
#include "platform/win32/render_fp_environment.h"
#include "core/config.h"
#include "core/log.h"
#include <array>

namespace nfs::platform::perf {
namespace {
constexpr unsigned StageCount = static_cast<unsigned>(Stage::Count);
constexpr unsigned BufferWaitCapacity = 16;
struct BufferWait {
    std::int64_t begin = 0, end = 0;
    unsigned source = 0, endStage = 0;
};
static_assert(sizeof(BufferWait) == 24);
struct PoolTotals {
    std::uint64_t groups = 0, cancelled = 0, invalid = 0, jobs = 0, completed = 0;
    std::uint64_t participants = 0, contributors = 0, callerCompleted = 0;
    std::uint64_t occupied = 0, elapsed = 0, wait = 0;
    std::uint64_t cpuGroups = 0, samples = 0, failures = 0, cpu = 0, maximum = 0, clockPair = 0;
    std::uint64_t callerCpu = 0, workerCpu = 0;
    unsigned minimumParticipants = 0, maximumParticipants = 0;
};
bool SameFrame(const FrameContext& a, const FrameContext& b) {
    return a.frame && a.frame == b.frame && a.renderStamp == b.renderStamp &&
        a.profile == b.profile && a.flowState == b.flowState && a.reserved == b.reserved;
}
struct Sample {
    struct Scene {
        std::uint64_t calls = 0, inclusive = 0, exclusive = 0, visited = 0, emitted = 0, frequency = 0;
    };
    FrameContext context;
    // Absolute bounds exclude the emergency EndFrame dump; total keeps its old meaning.
    std::uint64_t begin = 0, end = 0, presentBegin = 0, presentEnd = 0;
    std::uint64_t presentOccurrences = 0, presentClockFailures = 0;
    std::array<std::uint64_t, StageCount> stages{};
    std::array<unsigned, 4> leases{};
    std::uint64_t total = 0, batches = 0, jobs = 0, batchTicks = 0, waitTicks = 0;
    std::array<std::uint64_t, 3> occupied{};
    std::array<unsigned, 3> completed{};
    std::array<PoolJobCpu, 3> jobCpu{};
    PoolTotals pool;
    std::array<unsigned, 8> drainCounts{};
    std::array<std::uint64_t, 8> drainNs{};
    std::array<BufferWait, BufferWaitCapacity> bufferWaits{};
    unsigned bufferWaitCount = 0, activeStage = 0;
    std::uint64_t bufferWaitDropped = 0;
    bool stageTrackingValid = false;
    std::uint64_t backpressureNs = 0, flushNs = 0, frameWallNs = 0;
    std::uint64_t parent = 0, previousFrame = 0, childrenNs = 0;
    unsigned depth = 0, children = 0, overflow = 0;
    unsigned backpressureCount = 0;
    unsigned mask = 0;
    bool loading = false;
    std::array<Scene, 3> scene{};
};
thread_local FrameContext current;
thread_local Sample sample;
thread_local std::uint64_t started = 0;
thread_local std::array<Sample, 120> pending;
thread_local unsigned pendingCount = 0;
thread_local std::uint64_t sequence = 0;
thread_local std::uint64_t previousBegin = 0;
thread_local std::uint64_t previousRootFrame = 0;
struct ParentFrame { FrameContext context; Sample sample; std::uint64_t started; };
// Eight simultaneous capture frames cover bounded recursive loading pumps.
thread_local std::array<ParentFrame, 7> parents;
thread_local unsigned frameDepth = 0, overflowDepth = 0;
thread_local FrameContext overflowParent;
thread_local std::uint64_t overflowStarted = 0;
thread_local bool workerThread = false;
struct PoolSample {
    FrameContext context;
    std::array<unsigned, 4> leases{};
    unsigned batches = 0, jobs = 0;
    std::uint64_t elapsed = 0, wait = 0;
    std::array<unsigned, 3> completed{};
    std::array<std::uint64_t, 3> occupied{};
    std::array<PoolJobCpu, 3> jobCpu{};
    PoolTotals pool;
};
thread_local PoolSample workerSample;
thread_local std::array<PoolSample, 32> workerPending;
thread_local unsigned workerPendingCount = 0;
void LogPoolJobCpu(const FrameContext& frame, bool worker,
                   const std::array<PoolJobCpu, 3>& cpu, const PoolTotals& pool) {
    LogInfo("PERF_POOL_JOB_CPU v=1 frame=%llu stamp=%u active_profile=%u source=%s samples=%u,%u,%u cpu_total_ns=%llu,%llu,%llu cpu_max_ns=%llu,%llu,%llu clock_probe_ns=%llu,%llu,%llu clock_failures=%u,%u,%u slot_scope=first3 scalable_groups=%llu",
        static_cast<unsigned long long>(frame.frame), frame.renderStamp, frame.profile, worker ? "worker" : "owner",
        cpu[0].samples, cpu[1].samples, cpu[2].samples,
        static_cast<unsigned long long>(cpu[0].total), static_cast<unsigned long long>(cpu[1].total),
        static_cast<unsigned long long>(cpu[2].total),
        static_cast<unsigned long long>(cpu[0].maximum), static_cast<unsigned long long>(cpu[1].maximum),
        static_cast<unsigned long long>(cpu[2].maximum),
        static_cast<unsigned long long>(cpu[0].clockPair), static_cast<unsigned long long>(cpu[1].clockPair),
        static_cast<unsigned long long>(cpu[2].clockPair), cpu[0].failures, cpu[1].failures, cpu[2].failures,
        static_cast<unsigned long long>(pool.groups));
}
void LogPoolGroups(const FrameContext& frame, bool worker, const PoolTotals& s) {
    if (!s.groups && !s.invalid) return;
    // Keep each row within the logger's bounded buffer even for 64-bit totals.
    LogInfo("PERF_POOL_GROUP v=2 frame=%llu stamp=%u active_profile=%u flow=%u source=%s groups=%llu cancelled_groups=%llu invalid_groups=%llu jobs=%llu completed=%llu participant_slots=%llu contributing_runs=%llu participant_min=%u participant_max=%u caller_groups=%llu worker_slots=%llu caller_completed=%llu occupied_ns=%llu batch_ns=%llu wait_ns=%llu",
        static_cast<unsigned long long>(frame.frame), frame.renderStamp, frame.profile, frame.flowState,
        worker ? "worker" : "owner", static_cast<unsigned long long>(s.groups),
        static_cast<unsigned long long>(s.cancelled), static_cast<unsigned long long>(s.invalid),
        static_cast<unsigned long long>(s.jobs), static_cast<unsigned long long>(s.completed),
        static_cast<unsigned long long>(s.participants), static_cast<unsigned long long>(s.contributors),
        s.minimumParticipants, s.maximumParticipants, static_cast<unsigned long long>(s.groups),
        static_cast<unsigned long long>(s.participants - s.groups), static_cast<unsigned long long>(s.callerCompleted),
        static_cast<unsigned long long>(s.occupied), static_cast<unsigned long long>(s.elapsed),
        static_cast<unsigned long long>(s.wait));
    LogInfo("PERF_POOL_GROUP_CPU v=2 frame=%llu stamp=%u active_profile=%u source=%s groups=%llu cpu_groups=%llu cpu_samples=%llu cpu_total_ns=%llu cpu_max_ns=%llu clock_probe_ns=%llu clock_failures=%llu caller_cpu_ns=%llu worker_cpu_ns=%llu",
        static_cast<unsigned long long>(frame.frame), frame.renderStamp, frame.profile, worker ? "worker" : "owner",
        static_cast<unsigned long long>(s.groups), static_cast<unsigned long long>(s.cpuGroups),
        static_cast<unsigned long long>(s.samples), static_cast<unsigned long long>(s.cpu),
        static_cast<unsigned long long>(s.maximum), static_cast<unsigned long long>(s.clockPair),
        static_cast<unsigned long long>(s.failures), static_cast<unsigned long long>(s.callerCpu),
        static_cast<unsigned long long>(s.workerCpu));
}
void FlushWorkerPending() {
    if (!workerPendingCount) return;
    const auto begin = Timestamp();
    for (unsigned i = 0; i < workerPendingCount; ++i) {
        const auto& s = workerPending[i];
        LogInfo("PERF_POOL v=1 frame=%llu stamp=%u active_profile=%u flow=%u leases=%u,%u,%u,%u batches=%u jobs=%u batch_ns=%llu wait_ns=%llu completed=%u,%u,%u occupied_ns=%llu,%llu,%llu slot_scope=first3 scalable_groups=%llu",
            static_cast<unsigned long long>(s.context.frame), s.context.renderStamp, s.context.profile, s.context.flowState,
            s.leases[0], s.leases[1], s.leases[2], s.leases[3], s.batches, s.jobs,
            static_cast<unsigned long long>(s.elapsed), static_cast<unsigned long long>(s.wait),
            s.completed[0], s.completed[1], s.completed[2],
            static_cast<unsigned long long>(s.occupied[0]), static_cast<unsigned long long>(s.occupied[1]),
            static_cast<unsigned long long>(s.occupied[2]), static_cast<unsigned long long>(s.pool.groups));
        if (s.batches) LogPoolJobCpu(s.context, true, s.jobCpu, s.pool);
        LogPoolGroups(s.context, true, s.pool);
    }
    const auto ended = Timestamp();
    LogInfo("PERF_POOL_DUMP v=1 frame=%llu rows=%u dump_ns=%llu",
        static_cast<unsigned long long>(current.frame), workerPendingCount,
        static_cast<unsigned long long>(ended >= begin ? ended - begin : 0));
    workerPendingCount = 0;
}
void RetireWorkerSample() {
    unsigned leases = 0;
    for (const auto count : workerSample.leases) leases += count;
    if (leases || workerSample.batches || workerSample.pool.invalid) {
        if (workerPendingCount == workerPending.size()) FlushWorkerPending();
        workerPending[workerPendingCount++] = workerSample;
    }
    workerSample = {};
}
void FlushPending() {
    for (unsigned i = 0; i < pendingCount; ++i) {
        const auto& s = pending[i];
        LogInfo("PERF_CPU v=1 frame=%llu stamp=%u requested_profile=%u flow=%u loading=%u mask=%x total_ns=%llu stages_ns=%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu leases=%u,%u,%u,%u batches=%llu jobs=%llu batch_ns=%llu wait_ns=%llu completed=%u,%u,%u occupied_ns=%llu,%llu,%llu slot_scope=first3 scalable_groups=%llu",
            static_cast<unsigned long long>(s.context.frame), s.context.renderStamp, s.context.profile,
            s.context.flowState, s.loading, s.mask, static_cast<unsigned long long>(s.total),
            static_cast<unsigned long long>(s.stages[0]), static_cast<unsigned long long>(s.stages[1]),
            static_cast<unsigned long long>(s.stages[2]), static_cast<unsigned long long>(s.stages[3]),
            static_cast<unsigned long long>(s.stages[4]), static_cast<unsigned long long>(s.stages[5]),
            static_cast<unsigned long long>(s.stages[6]), static_cast<unsigned long long>(s.stages[7]),
            static_cast<unsigned long long>(s.stages[8]), static_cast<unsigned long long>(s.stages[9]),
            static_cast<unsigned long long>(s.stages[10]), static_cast<unsigned long long>(s.stages[11]),
            static_cast<unsigned long long>(s.stages[12]), static_cast<unsigned long long>(s.stages[13]),
            static_cast<unsigned long long>(s.stages[14]), s.leases[0], s.leases[1], s.leases[2], s.leases[3],
            static_cast<unsigned long long>(s.batches), static_cast<unsigned long long>(s.jobs),
            static_cast<unsigned long long>(s.batchTicks), static_cast<unsigned long long>(s.waitTicks),
            s.completed[0], s.completed[1], s.completed[2],
            static_cast<unsigned long long>(s.occupied[0]), static_cast<unsigned long long>(s.occupied[1]),
            static_cast<unsigned long long>(s.occupied[2]), static_cast<unsigned long long>(s.pool.groups));
        {
            render::detail::ScopedNativeFpEnvironment saved;
            LogInfo("PERF_CPU_BOUNDS v=1 frame=%llu stamp=%u requested_profile=%u flow=%u begin_ns=%llu end_ns=%llu valid=%u present_begin_ns=%llu present_end_ns=%llu present_occurrences=%llu present_clock_failures=%llu present_envelope_valid=%u clock=qpc_ns bounds=before_emergency_dump present=envelope_not_sum",
                static_cast<unsigned long long>(s.context.frame), s.context.renderStamp, s.context.profile, s.context.flowState,
                static_cast<unsigned long long>(s.begin), static_cast<unsigned long long>(s.end),
                s.begin && s.end >= s.begin ? 1u : 0u,
                static_cast<unsigned long long>(s.presentBegin), static_cast<unsigned long long>(s.presentEnd),
                static_cast<unsigned long long>(s.presentOccurrences), static_cast<unsigned long long>(s.presentClockFailures),
                s.stageTrackingValid && s.presentOccurrences && !s.presentClockFailures && s.presentBegin && s.presentEnd >= s.presentBegin ? 1u : 0u);
        }
        if (s.batches) LogPoolJobCpu(s.context, false, s.jobCpu, s.pool);
        LogPoolGroups(s.context, false, s.pool);
        LogInfo("PERF_QUEUE v=1 frame=%llu previous_frame=%llu previous_frame_wall_ns=%llu flush_ns=%llu drain_counts=%u,%u,%u,%u,%u,%u,%u,%u drain_ns=%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu backpressure_count=%u backpressure_ns=%llu",
            static_cast<unsigned long long>(s.context.frame), static_cast<unsigned long long>(s.previousFrame),
            static_cast<unsigned long long>(s.frameWallNs),
            static_cast<unsigned long long>(s.flushNs),
            s.drainCounts[0], s.drainCounts[1], s.drainCounts[2], s.drainCounts[3],
            s.drainCounts[4], s.drainCounts[5], s.drainCounts[6], s.drainCounts[7],
            static_cast<unsigned long long>(s.drainNs[0]), static_cast<unsigned long long>(s.drainNs[1]),
            static_cast<unsigned long long>(s.drainNs[2]), static_cast<unsigned long long>(s.drainNs[3]),
            static_cast<unsigned long long>(s.drainNs[4]), static_cast<unsigned long long>(s.drainNs[5]),
            static_cast<unsigned long long>(s.drainNs[6]), static_cast<unsigned long long>(s.drainNs[7]),
            s.backpressureCount, static_cast<unsigned long long>(s.backpressureNs));
        if (s.bufferWaitCount || s.bufferWaitDropped) {
            LogInfo("PERF_BUFFER_WAIT_SUMMARY v=1 frame=%llu stored=%u dropped=%llu capacity=16 stage_scope=record_end clock=steady",
                static_cast<unsigned long long>(s.context.frame), s.bufferWaitCount,
                static_cast<unsigned long long>(s.bufferWaitDropped));
            for (unsigned j = 0; j < s.bufferWaitCount; ++j) {
                const auto& wait = s.bufferWaits[j];
                const bool valid = wait.begin >= 0 && wait.end >= wait.begin;
                LogInfo("PERF_BUFFER_WAIT v=1 frame=%llu stamp=%u requested_profile=%u flow=%u index=%u source=%u stage_end=%u stage_valid=%u begin_steady_ns=%lld end_steady_ns=%lld clock_valid=%u",
                    static_cast<unsigned long long>(s.context.frame), s.context.renderStamp,
                    s.context.profile, s.context.flowState, j, wait.source, wait.endStage,
                    wait.endStage < StageCount ? 1u : 0u,
                    static_cast<long long>(wait.begin), static_cast<long long>(wait.end), valid ? 1u : 0u);
            }
        }
        LogInfo("PERF_NEST v=1 frame=%llu parent=%llu depth=%u children=%u children_ns=%llu exclusive_total_ns=%llu overflow=%u",
            static_cast<unsigned long long>(s.context.frame), static_cast<unsigned long long>(s.parent),
            s.depth, s.children, static_cast<unsigned long long>(s.childrenNs),
            static_cast<unsigned long long>(s.total >= s.childrenNs ? s.total - s.childrenNs : 0), s.overflow);
        for (unsigned stage = 0; stage < s.scene.size(); ++stage) {
            const auto& scene = s.scene[stage];
            if (!scene.calls) continue;
            const auto ns = [&](std::uint64_t ticks) {
                return ticks / scene.frequency * 1000000000ull +
                    ticks % scene.frequency * 1000000000ull / scene.frequency;
            };
            LogInfo("PERF_SCENE v=1 frame=%llu stamp=%u requested_profile=%u stage=%u calls=%llu inclusive_ns=%llu exclusive_ns=%llu visited=%llu emitted=%llu",
                static_cast<unsigned long long>(s.context.frame), s.context.renderStamp, s.context.profile, stage,
                static_cast<unsigned long long>(scene.calls), static_cast<unsigned long long>(ns(scene.inclusive)),
                static_cast<unsigned long long>(ns(scene.exclusive)), static_cast<unsigned long long>(scene.visited),
                static_cast<unsigned long long>(scene.emitted));
        }
    }
    pendingCount = 0;
}
}
std::uint64_t Timestamp() {
    long long value = 0, frequency = 0;
    static thread_local long long cachedFrequency = 0;
    if (!cachedFrequency) {
        QueryPerformanceFrequency(&frequency);
        cachedFrequency = frequency;
    }
    if (cachedFrequency <= 0 || !QueryPerformanceCounter(&value)) return 0;
    // Split the conversion to avoid a long-running counter multiplication overflow.
    return static_cast<std::uint64_t>(value / cachedFrequency) * 1000000000ull +
        static_cast<std::uint64_t>(value % cachedFrequency) * 1000000000ull / cachedFrequency;
}
const FrameContext& CurrentFrame() { return current; }
void BeginWorker() { workerThread = true; current = {}; workerSample = {}; }
void SetWorkerFrame(const FrameContext& requested) {
    if (!workerThread) return;
    const FrameContext frame = PerfCaptureEnabled() ? requested : FrameContext{};
    if (current.frame != frame.frame || current.renderStamp != frame.renderStamp ||
        current.profile != frame.profile || current.flowState != frame.flowState || current.reserved != frame.reserved) {
        RetireWorkerSample();
        current = frame;
        workerSample.context = frame;
    }
}
void EndWorker() {
    if (!workerThread) return;
    RetireWorkerSample();
    FlushWorkerPending();
    current = {};
    workerThread = false;
}
void FlushWorker() {
    if (!workerThread) return;
    RetireWorkerSample();
    FlushWorkerPending();
    workerSample.context = current;
}
void Flush() { FlushPending(); ::nfs::ai::pursuit_perf::Flush(); }
void BeginFrame(std::uint32_t stamp, std::uint32_t profile, std::uint32_t flow) {
    if (!PerfCaptureEnabled()) { current = {}; return; }
    const auto id = ++sequence;
    if (overflowDepth || frameDepth == parents.size() + 1) {
        if (!overflowDepth) {
            overflowParent = current;
            overflowStarted = Timestamp();
            ++sample.children;
        }
        ++sample.overflow;
        ++overflowDepth;
        current = {};
        LogInfo("PERF_NEST_OVERFLOW v=1 frame=%llu parent=%llu capacity=8 level=%u",
            static_cast<unsigned long long>(id), static_cast<unsigned long long>(overflowParent.frame), overflowDepth);
        return;
    }
    const auto parent = frameDepth ? current.frame : 0;
    if (frameDepth) parents[frameDepth - 1] = {current, sample, started};
    ++frameDepth;
    // Account for capture I/O in this frame, rather than hide it from wall time.
    started = Timestamp();
    std::uint64_t flushNs = 0;
    // Retire small batches instead of stalling one frame on a full-ring dump.
    if (pendingCount != 0) {
        FlushPending();
        const auto ended = Timestamp();
        flushNs = ended >= started ? ended - started : 0;
    }
    current = {id, stamp, profile, flow};
    sample = {};
    sample.activeStage = StageCount;
    sample.stageTrackingValid = true;
    sample.context = current;
    sample.begin = started;
    sample.flushNs = flushNs;
    sample.parent = parent;
    sample.depth = frameDepth - 1;
    if (!parent) {
        sample.frameWallNs = previousBegin && started >= previousBegin ? started - previousBegin : 0;
        sample.previousFrame = previousRootFrame;
        previousBegin = started;
        previousRootFrame = id;
    }
}
void EndFrame(bool loading) {
    if (overflowDepth) {
        if (--overflowDepth == 0) {
            const auto now = Timestamp();
            sample.childrenNs += now >= overflowStarted ? now - overflowStarted : 0;
            current = overflowParent;
        }
        return;
    }
    if (!current.frame || !frameDepth) return;
    const auto now = Timestamp();
    sample.end = now;
    sample.total = now >= started ? now - started : 0;
    sample.loading = loading;
    // An inner frame can fill the ring before its parent completes.
    if (pendingCount == pending.size()) {
        const auto begin = Timestamp();
        FlushPending();
        const auto end = Timestamp();
        const auto dump = end >= begin ? end - begin : 0;
        sample.flushNs += dump;
        sample.total += dump;
    }
    const auto elapsed = sample.total;
    pending[pendingCount++] = sample;
    if (--frameDepth) {
        auto& parent = parents[frameDepth - 1];
        current = parent.context;
        sample = parent.sample;
        started = parent.started;
        sample.childrenNs += elapsed;
        ++sample.children;
    }
    // Keep context until the next BeginFrame for render completion correlation.
}
ScopeStage::ScopeStage(Stage stage) : stage_(stage), started_(0) {
    // The ordinary disabled path must not touch the capture sample's TLS pages.
    if (!current.frame || workerThread) return;
    frame_ = current.frame;
    childrenAtStart_ = sample.childrenNs;
    started_ = Timestamp();
    if (started_ && frameDepth) {
        reserved_ = sample.activeStage;
        sample.activeStage = static_cast<unsigned>(stage_);
    } else if (current.frame && frameDepth && !workerThread) {
        sample.stageTrackingValid = false;
    }
}
ScopeStage::~ScopeStage() { Finish(); }
void ScopeStage::Finish() {
    if (!started_) return;
    if (frame_ != current.frame || !frameDepth) {
        // A mismatched lifetime must not leave a stale stage on parent restore.
        if (sample.context.frame == frame_) sample.stageTrackingValid = false;
        else for (unsigned i = 0; i + 1 < frameDepth; ++i) {
            if (parents[i].context.frame == frame_) {
                parents[i].sample.stageTrackingValid = false;
                break;
            }
        }
        started_ = 0;
        return;
    }
    const auto now = Timestamp();
    const auto inclusive = now >= started_ ? now - started_ : 0;
    const auto children = sample.childrenNs - childrenAtStart_;
    sample.stages[static_cast<unsigned>(stage_)] += inclusive >= children ? inclusive - children : 0;
    if (stage_ == Stage::Present) {
        if (!sample.presentOccurrences || started_ < sample.presentBegin) sample.presentBegin = started_;
        if (now > sample.presentEnd) sample.presentEnd = now;
        ++sample.presentOccurrences;
        if (!now || now < started_) ++sample.presentClockFailures;
    }
    sample.mask |= 1u << static_cast<unsigned>(stage_);
    sample.activeStage = reserved_;
    started_ = 0;
}
void RecordLease(LeaseReason reason) {
    if (!current.frame) return;
    if (workerThread) ++workerSample.leases[static_cast<unsigned>(reason)];
    else ++sample.leases[static_cast<unsigned>(reason)];
}
void RecordScene(unsigned stage, std::uint64_t inclusive, std::uint64_t exclusive,
                 std::uint64_t visited, std::uint64_t emitted, std::uint64_t frequency) {
    if (workerThread || !current.frame || stage >= sample.scene.size() || !frequency) return;
    auto& scene = sample.scene[stage];
    ++scene.calls;
    scene.inclusive += inclusive;
    scene.exclusive += exclusive;
    scene.visited += visited;
    scene.emitted += emitted;
    scene.frequency = frequency;
}
void RecordQueue(const FrameContext& frame, unsigned reason, std::uint64_t ns) {
    if (workerThread || !frame.frame || frame.frame != current.frame || reason >= sample.drainNs.size()) return;
    ++sample.drainCounts[reason];
    sample.drainNs[reason] += ns;
}
void RecordBufferWait(const FrameContext& frame, BufferWaitSource source,
                      std::int64_t beginSteadyNs, std::int64_t endSteadyNs) {
    if (workerThread || !frameDepth || !SameFrame(frame, current) ||
        static_cast<unsigned>(source) >= static_cast<unsigned>(BufferWaitSource::Count)) return;
    if (sample.bufferWaitCount == sample.bufferWaits.size()) {
        ++sample.bufferWaitDropped;
        return;
    }
    sample.bufferWaits[sample.bufferWaitCount++] = {
        beginSteadyNs, endSteadyNs, static_cast<unsigned>(source),
        sample.stageTrackingValid ? sample.activeStage : StageCount};
}
void RecordBackpressure(const FrameContext& frame, std::uint64_t ns) {
    if (workerThread || !frame.frame || frame.frame != current.frame) return;
    ++sample.backpressureCount;
    sample.backpressureNs += ns;
}
void RecordBatch(const FrameContext& frame, unsigned jobs, std::uint64_t elapsed,
                 std::uint64_t wait, const unsigned* completed, const std::uint64_t* occupied) {
    if (!SameFrame(frame, current)) return;
    if (workerThread) {
        ++workerSample.batches;
        workerSample.jobs += jobs;
        workerSample.elapsed += elapsed;
        workerSample.wait += wait;
        for (unsigned i = 0; i < 3; ++i) {
            workerSample.completed[i] += completed[i];
            workerSample.occupied[i] += occupied[i];
        }
        return;
    }
    ++sample.batches;
    sample.jobs += jobs;
    sample.batchTicks += elapsed;
    sample.waitTicks += wait;
    for (unsigned i = 0; i < 3; ++i) {
        sample.completed[i] += completed[i];
        sample.occupied[i] += occupied[i];
    }
}
void RecordPoolJobCpu(const FrameContext& frame, const PoolJobCpu* participants) {
    if (!SameFrame(frame, current)) return;
    auto& target = workerThread ? workerSample.jobCpu : sample.jobCpu;
    for (unsigned i = 0; i < 3; ++i) {
        target[i].samples += participants[i].samples;
        target[i].failures += participants[i].failures;
        target[i].total += participants[i].total;
        target[i].clockPair += participants[i].clockPair;
        if (participants[i].maximum > target[i].maximum)
            target[i].maximum = participants[i].maximum;
    }
}
void RecordPoolGroup(const FrameContext& frame, unsigned jobs, std::uint64_t elapsed,
                     std::uint64_t wait, unsigned participantCount, unsigned callerIndex,
                     const unsigned* completed, const std::uint64_t* occupied,
                     const PoolJobCpu* cpu, bool cancelled) {
    if (!SameFrame(frame, current)) return;
    auto& totals = workerThread ? workerSample.pool : sample.pool;
    if (!participantCount || participantCount > PoolParticipantLimit ||
        callerIndex >= participantCount || !completed || !occupied) {
        ++totals.invalid;
        return;
    }
    ++totals.groups;
    totals.cancelled += cancelled;
    totals.cpuGroups += cpu != nullptr;
    totals.jobs += jobs;
    totals.participants += participantCount;
    totals.elapsed += elapsed;
    totals.wait += wait;
    if (!totals.minimumParticipants || participantCount < totals.minimumParticipants)
        totals.minimumParticipants = participantCount;
    if (participantCount > totals.maximumParticipants) totals.maximumParticipants = participantCount;
    totals.callerCompleted += completed[callerIndex];
    // Legacy rows retain only physical slots 0..2, explicitly labelled first3.
    // Zero padding belongs here, never in a potentially shorter caller array.
    unsigned legacyCompleted[3]{};
    std::uint64_t legacyOccupied[3]{};
    PoolJobCpu legacyCpu[3]{};
    for (unsigned i = 0; i < participantCount; ++i) {
        totals.completed += completed[i];
        totals.contributors += completed[i] != 0;
        totals.occupied += occupied[i];
        if (i < 3) {
            legacyCompleted[i] = completed[i];
            legacyOccupied[i] = occupied[i];
        }
        if (!cpu) continue;
        const auto& entry = cpu[i];
        totals.samples += entry.samples;
        totals.failures += entry.failures;
        totals.cpu += entry.total;
        totals.clockPair += entry.clockPair;
        if (entry.maximum > totals.maximum) totals.maximum = entry.maximum;
        if (i == callerIndex) totals.callerCpu += entry.total;
        else totals.workerCpu += entry.total;
        if (i < 3) legacyCpu[i] = entry;
    }
    RecordBatch(frame, jobs, elapsed, wait, legacyCompleted, legacyOccupied);
    if (cpu) RecordPoolJobCpu(frame, legacyCpu);
}
}
