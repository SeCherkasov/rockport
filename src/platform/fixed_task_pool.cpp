#include "platform/fixed_task_pool.h"
#include "core/config.h"
#include "platform/perf_capture.h"
#include "platform/perf_scene_capture.h"
#include "platform/runtime_cleanup.h"
#include "core/log.h"
#include "platform/win32/render_fp_environment.h"

#include <atomic>
#include <chrono>
#include <climits>
#include <condition_variable>
#include <mutex>
#include <optional>
#include <thread>

#ifdef _WIN32
#include <windows.h>
#else
#include <ctime>
#include <pthread.h>
#include <sched.h>
extern "C" void nfs_linux_initialize_thread();
#endif

namespace nfs::platform {
static_assert(kMaxComputeParticipants == perf::PoolParticipantLimit);
namespace {
thread_local bool ownsBatch = false;
thread_local bool executingTask = false;

bool ThreadCpuTime(std::uint64_t& result) {
#ifdef _WIN32
    FILETIME created, exited, kernel, user;
    if (!GetThreadTimes(GetCurrentThread(), &created, &exited, &kernel, &user)) return false;
    const auto ticks = [](FILETIME value) {
        return (std::uint64_t(value.dwHighDateTime) << 32) | value.dwLowDateTime;
    };
    result = (ticks(kernel) + ticks(user)) * 100;
#else
    timespec value{};
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &value)) return false;
    result = std::uint64_t(value.tv_sec) * 1000000000 + value.tv_nsec;
#endif
    return true;
}
unsigned WorkerBudget() {
    unsigned cpus = 0;
#ifdef _WIN32
    DWORD_PTR process = 0, system = 0;
    if (GetProcessAffinityMask(GetCurrentProcess(), &process, &system))
        for (; process; process &= process - 1) ++cpus;
#else
    cpu_set_t affinity;
    CPU_ZERO(&affinity);
    if (!sched_getaffinity(0, sizeof(affinity), &affinity))
        cpus = static_cast<unsigned>(CPU_COUNT(&affinity));
#endif
    if (!cpus) cpus = std::thread::hardware_concurrency();
    // Affinity bounds availability, not physical-core topology. Reserve one
    // logical CPU for the owner/runtime and conservatively cap persistent workers.
    return cpus > kMaxComputeParticipants ? kMaxComputeParticipants - 1 : cpus ? cpus - 1 : 0;
}
struct Group {
    bool reserved = false, submitted = false, result = false, recorded = false;
    std::thread::id owner;
    std::atomic<unsigned> next{0};
    std::atomic<bool> cancelled{false};
    unsigned count = 0, active = 0, claimWidth = 1;
    NativeFpMode fpMode;
    void (*task)(void*, unsigned) = nullptr;
    void* context = nullptr;
    perf::FrameContext frame;
    std::uint64_t started = 0;
    unsigned completed[kMaxComputeParticipants]{};
    std::uint64_t occupied[kMaxComputeParticipants]{};
    perf::PoolJobCpu cpu[kMaxComputeParticipants]{};
};
struct Pool;
std::atomic<Pool*> activePool{};
struct Pool {
    std::mutex lease, mutex;
    std::condition_variable ready, finished;
    Group groups[kMaxComputeGroups];
    bool stopping = false;
    unsigned workerCount = 0, cursor = 0;
    struct WorkerStart { Pool* pool; unsigned index; } starts[kMaxComputeParticipants - 1]{};
#ifdef _WIN32
    HANDLE workers[kMaxComputeParticipants - 1]{};
    static DWORD WINAPI Entry(void* state) {
        auto& start = *static_cast<WorkerStart*>(state);
        start.pool->Work(start.index);
        return 0;
    }
#else
    pthread_t workers[kMaxComputeParticipants - 1]{};
    static void* Entry(void* state) {
        auto& start = *static_cast<WorkerStart*>(state);
#if defined(__i386__)
        nfs_linux_initialize_thread();
#endif
        pthread_setname_np(pthread_self(), "rockport-cpu");
        start.pool->Work(start.index);
        return nullptr;
    }
#endif
    Pool() {
        const unsigned available = WorkerBudget();
        const int requested = ConfiguredComputeWorkers();
        const unsigned budget = requested < 0 || static_cast<unsigned>(requested) > available
            ? available : static_cast<unsigned>(requested);
#ifndef _WIN32
        pthread_attr_t attributes;
        if (pthread_attr_init(&attributes)) return;
        if (pthread_attr_setstacksize(&attributes, 1024 * 1024)) {
            pthread_attr_destroy(&attributes);
            return;
        }
#endif
        for (unsigned i = 0; i < budget; ++i) {
            starts[i] = {this, i};
#ifdef _WIN32
            workers[i] = CreateThread(nullptr, 1024 * 1024, Entry, &starts[i],
                                      STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr);
            if (!workers[i]) break;
#else
            if (pthread_create(&workers[i], &attributes, Entry, &starts[i])) break;
#endif
            ++workerCount;
        }
#ifndef _WIN32
        pthread_attr_destroy(&attributes);
#endif
        activePool.store(this);
        LogInfo("Compute pool: requested=%d available=%u workers=%u", requested, available, workerCount);
    }
    ~Pool() { StopWorkers(); }
    void StopWorkers() {
        {
            std::lock_guard lock(mutex);
            if (stopping) return;
            stopping = true;
        }
        ready.notify_all();
        for (unsigned i = 0; i < workerCount; ++i) {
#ifdef _WIN32
            WaitForSingleObject(workers[i], INFINITE);
            CloseHandle(workers[i]);
#else
            pthread_join(workers[i], nullptr);
#endif
        }
    }
    bool Pending(const Group& group) const {
        return group.submitted && !group.cancelled.load(std::memory_order_acquire) &&
               group.next.load(std::memory_order_relaxed) < group.count;
    }
    Group* Select() {
        // A bounded activation gives independent groups a turn, even when another
        // group has a long queue. Selection and active ownership share this lock.
        for (unsigned i = 0; i < kMaxComputeGroups; ++i) {
            const unsigned index = (cursor + i) % kMaxComputeGroups;
            auto& group = groups[index];
            if (group.count > 1 && Pending(group)) {
                cursor = (index + 1) % kMaxComputeGroups;
                return &group;
            }
        }
        return nullptr;
    }
    void Consume(Group& group, unsigned participant, unsigned quantum) {
        const auto started = group.frame.frame ? perf::Timestamp() : 0;
        auto& cpu = group.cpu[participant];
        if (started) {
            std::uint64_t first = 0, last = 0;
            if (ThreadCpuTime(first) && ThreadCpuTime(last) && last >= first)
                cpu.clockPair = last - first;
            else ++cpu.failures;
        }
        render::detail::ScopedNativeFpEnvironment environment;
        group.fpMode.Apply();
        const bool previous = executingTask;
        executingTask = true;
        while (quantum && !group.cancelled.load(std::memory_order_acquire)) {
            unsigned first, last;
            if (group.claimWidth == 1) {
                first = group.next.fetch_add(1, std::memory_order_relaxed);
                if (first >= group.count) break;
                last = first + 1;
            } else {
                first = group.next.load(std::memory_order_relaxed);
                for (;;) {
                    if (first >= group.count || group.cancelled.load(std::memory_order_acquire)) break;
                    const unsigned left = group.count - first;
                    last = first + (left < group.claimWidth ? left : group.claimWidth);
                    if (group.next.compare_exchange_weak(first, last, std::memory_order_relaxed)) break;
                }
                if (first >= group.count || group.cancelled.load(std::memory_order_acquire)) break;
            }
            for (unsigned index = first; index != last; ++index) {
                if (group.cancelled.load(std::memory_order_acquire)) break;
                std::uint64_t firstCpu = 0, lastCpu = 0;
                const bool measured = started && ThreadCpuTime(firstCpu);
                group.task(group.context, index);
                if (started) {
                    ++group.completed[participant];
                    if (measured && ThreadCpuTime(lastCpu) && lastCpu >= firstCpu) {
                        const auto elapsed = lastCpu - firstCpu;
                        ++cpu.samples;
                        cpu.total += elapsed;
                        if (elapsed > cpu.maximum) cpu.maximum = elapsed;
                    } else ++cpu.failures;
                }
            }
            --quantum;
        }
        executingTask = previous;
        if (started) {
            const auto ended = perf::Timestamp();
            group.occupied[participant] += ended >= started ? ended - started : 0;
        }
    }
    void Finish(Group& group) {
        std::lock_guard lock(mutex);
        --group.active;
        finished.notify_all();
    }
    void Join(Group& group) {
        std::unique_lock lock(mutex);
        finished.wait(lock, [&] { return group.active == 0 && !Pending(group); });
    }
    void Work(unsigned participant) {
        std::unique_lock lock(mutex);
        for (;;) {
            Group* group = nullptr;
            ready.wait(lock, [&] { return stopping || (group = Select()) != nullptr; });
            if (stopping) return;
            ++group->active;
            lock.unlock();
            Consume(*group, participant, 16);
            lock.lock();
            --group->active;
            finished.notify_all();
        }
    }
};
Pool& GetPool() { static Pool pool; return pool; }
Group* Owned(void* state) {
    auto* group = static_cast<Group*>(state);
    return group && group->owner == std::this_thread::get_id() && !executingTask ? group : nullptr;
}
void RecordJoined(Pool& pool, Group& group, std::uint64_t waiting) {
    if (group.recorded) return;
    group.recorded = true;
    if (!group.started) return;
    const auto ended = perf::Timestamp();
    perf::RecordPoolGroup(group.frame, group.count, ended >= group.started ? ended - group.started : 0,
        ended >= waiting ? ended - waiting : 0, pool.workerCount + 1, pool.workerCount,
        group.completed, group.occupied, group.cpu, !group.result);
}
}  // namespace

void FinishComputeWorkers() {
    if (auto* pool = activePool.exchange(nullptr)) pool->StopWorkers();
}

ComputeTaskGroup::ComputeTaskGroup(bool enabled) { if (enabled) Acquire(); }
void ComputeTaskGroup::Acquire() {
    if (executingTask) return;
    const auto fpMode = NativeFpMode::Capture();
    if (!fpMode.ExceptionsMasked()) return;
    // Cold platform thread construction may execute FP library code. Restore
    // the original complete caller environment on normal and native exits.
    std::optional<render::detail::ScopedNativeFpEnvironment> environment;
    environment.emplace();
    struct Invocation {
        ComputeTaskGroup* self;
        NativeFpMode fpMode;
        std::optional<render::detail::ScopedNativeFpEnvironment>* environment;
    } call{this, fpMode, &environment};
    RunWithRuntimeCleanup([](void* state) {
        auto& call = *static_cast<Invocation*>(state);
        auto& pool = GetPool();
        std::lock_guard lock(pool.mutex);
        if (pool.stopping) return;
        for (auto& group : pool.groups) if (!group.reserved) {
            group.reserved = true;
            group.submitted = group.result = false;
            group.owner = std::this_thread::get_id();
            group.fpMode = call.fpMode.WithoutStatus();
            call.self->slot_ = &group;
            break;
        }
    }, [](void* state) {
        static_cast<Invocation*>(state)->environment->reset();
    }, &call);
}
ComputeTaskGroup::~ComputeTaskGroup() { Release(); }
unsigned ComputeTaskGroup::ParticipantCount() const { return slot_ ? GetPool().workerCount + 1 : 0; }
bool ComputeTaskGroup::Submit(unsigned count, void (*task)(void*, unsigned), void* context,
                              unsigned claimWidth) {
    auto* group = Owned(slot_);
    if (!group || !count || count > UINT_MAX - kMaxComputeParticipants || !task) return false;
    render::detail::ScopedNativeFpEnvironment environment;
    auto& pool = GetPool();
    {
        std::lock_guard lock(pool.mutex);
        if (group->submitted) return false;
        group->count = count;
        group->claimWidth = claimWidth > 4 ? 4u : claimWidth ? claimWidth : 1u;
        group->task = task;
        group->context = context;
        group->next.store(0, std::memory_order_relaxed);
        group->cancelled.store(false, std::memory_order_release);
        group->active = 0;
        group->result = false;
        group->recorded = false;
        group->frame = perf::CurrentFrame();
        group->started = group->frame.frame ? perf::Timestamp() : 0;
        if (group->frame.frame) {
            for (unsigned i = 0; i < kMaxComputeParticipants; ++i) {
                group->completed[i] = 0;
                group->occupied[i] = 0;
                group->cpu[i] = {};
            }
        }
        group->submitted = true;
    }
    if (count > 1) pool.ready.notify_all();
    return true;
}
bool ComputeTaskGroup::Wait() {
    auto* group = Owned(slot_);
    if (!group) return false;
    if (!group->submitted) return group->result;
    auto& pool = GetPool();
    std::optional<render::detail::ScopedNativeFpEnvironment> environment;
    environment.emplace();
    struct Invocation {
        Pool* pool;
        Group* group;
        std::optional<render::detail::ScopedNativeFpEnvironment>* environment;
        bool previousTask, ownerActive = false, completed = false;
    } call{&pool, group, &environment, executingTask};
    RunWithRuntimeCleanup([](void* state) {
        auto& call = *static_cast<Invocation*>(state);
        auto& group = *call.group;
        {
            std::lock_guard lock(call.pool->mutex);
            ++group.active;
            call.ownerActive = true;
        }
        call.pool->Consume(group, call.pool->workerCount, UINT_MAX);
        call.pool->Finish(group);
        call.ownerActive = false;
        const auto waiting = group.started ? perf::Timestamp() : 0;
        call.pool->Join(group);
        group.result = !group.cancelled.load(std::memory_order_acquire);
        RecordJoined(*call.pool, group, waiting);
        {
            std::lock_guard lock(call.pool->mutex);
            group.submitted = false;
            group.task = nullptr;
            group.context = nullptr;
        }
        call.completed = true;
    }, [](void* state) {
        auto& call = *static_cast<Invocation*>(state);
        if (!call.completed) {
            call.group->cancelled.store(true, std::memory_order_release);
            if (call.ownerActive) call.pool->Finish(*call.group);
            const auto waiting = call.group->started ? perf::Timestamp() : 0;
            call.pool->Join(*call.group);
            call.group->result = false;
            RecordJoined(*call.pool, *call.group, waiting);
            std::lock_guard lock(call.pool->mutex);
            call.group->submitted = false;
            call.group->result = false;
            call.group->task = nullptr;
            call.group->context = nullptr;
        }
        executingTask = call.previousTask;
        call.environment->reset();
    }, &call);
    return group->result;
}
void ComputeTaskGroup::Cancel() {
    auto* group = Owned(slot_);
    if (!group || !group->submitted) return;
    render::detail::ScopedNativeFpEnvironment environment;
    auto& pool = GetPool();
    group->cancelled.store(true, std::memory_order_release);
    const auto waiting = group->started ? perf::Timestamp() : 0;
    pool.Join(*group);
    group->result = false;
    RecordJoined(pool, *group, waiting);
    std::lock_guard lock(pool.mutex);
    group->submitted = group->result = false;
    group->task = nullptr;
    group->context = nullptr;
}
void ComputeTaskGroup::Release() {
    auto* group = Owned(slot_);
    if (!group) return;
    Cancel();
    auto& pool = GetPool();
    std::lock_guard lock(pool.mutex);
    group->reserved = false;
    slot_ = nullptr;
}

FixedTaskBatch::FixedTaskBatch(bool enabled) {
    if (!enabled) return;
    if (ownsBatch || executingTask) { perf::RecordLease(perf::LeaseReason::Nested); return; }
    if (!NativeFpMode::Capture().ExceptionsMasked()) {
        perf::RecordLease(perf::LeaseReason::UnmaskedFp); return;
    }
    group_.Acquire();
    if (!group_) { perf::RecordLease(perf::LeaseReason::Busy); return; }
    auto& pool = GetPool();
    if (pool.lease.try_lock()) {
        pool_ = &pool;
        ownsBatch = true;
        perf::RecordLease(perf::LeaseReason::Acquired);
    } else {
        group_.Release();
        perf::RecordLease(perf::LeaseReason::Busy);
    }
}
void FixedTaskBatch::Release() {
    if (pool_) {
        group_.Release();
        ownsBatch = false;
        static_cast<Pool*>(pool_)->lease.unlock();
        pool_ = nullptr;
    }
}
FixedTaskBatch::~FixedTaskBatch() { Release(); }
void FixedTaskBatch::Run(unsigned count, void (*task)(void*, unsigned), void* context,
                         unsigned claimWidth) {
    if (!pool_ || !count) return;
    struct Invocation {
        FixedTaskBatch* batch;
        unsigned count, width;
        void (*task)(void*, unsigned);
        void* context;
        bool completed = false;
    } call{this, count, claimWidth, task, context};
    RunWithRuntimeCleanup([](void* state) {
        auto& call = *static_cast<Invocation*>(state);
        if (call.batch->group_.Submit(call.count, call.task, call.context, call.width))
            call.batch->group_.Wait();
        call.completed = true;
    }, [](void* state) {
        auto& call = *static_cast<Invocation*>(state);
        if (!call.completed) call.batch->Release();
    }, &call);
}

void RecordCullBatch(unsigned sections, unsigned nodes, unsigned leaves,
                     unsigned fallbacks, bool parallel) {
    using Clock = std::chrono::steady_clock;
    static auto started = Clock::now();
    static unsigned long long calls = 0, batches = 0, totalSections = 0;
    static unsigned long long totalNodes = 0, totalLeaves = 0, totalFallbacks = 0;
    ++calls;
    batches += parallel;
    totalSections += sections;
    totalNodes += nodes;
    totalLeaves += leaves;
    totalFallbacks += fallbacks;
    const auto now = Clock::now();
    if (now - started < std::chrono::seconds(5)) return;
    LogInfo("Scenery cull: calls=%llu parallel=%llu sections=%llu nodes=%llu leaves=%llu fallbacks=%llu",
            calls, batches, totalSections, totalNodes, totalLeaves, totalFallbacks);
    started = now;
    calls = batches = totalSections = totalNodes = totalLeaves = totalFallbacks = 0;
}
}  // namespace nfs::platform
