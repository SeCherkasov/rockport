#include "platform/render/threaded_device.h"

#include "core/log.h"
#include "core/config.h"
#include "platform/win32/render_fp_environment.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <condition_variable>
#include <chrono>
#include <cstring>
#include <exception>
#include <limits>
#include <mutex>
#include <new>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>
#include <unordered_set>

#ifndef _WIN32
#include <pthread.h>
extern "C" void nfs_linux_initialize_thread();
#endif

namespace nfs::platform::render::gpu {
namespace {
// Keep at most four bounded packets in flight. Each ring slot retains its
// storage across uses; frame/FP boundaries still flush.
constexpr std::size_t CommandLimit = 1024, ByteLimit = 256 * 1024, BatchLimit = 4;
enum class DrainReason : unsigned { Other, Present, Readback, Initialize, Resize, Image, Buffer, Shader, Count };
using Operation = CommandOperation;
using Command = DeviceCommand;
struct Batch {
    std::vector<Command> commands;
    std::vector<DrawStateCommand> states;
    // Each slot owns one aligned allocation until the worker has exited. Only
    // [0, usedBytes) is a packet; Reset retains the slab for its next producer.
    std::unique_ptr<std::byte[]> bytes;
    std::size_t usedBytes = 0;
    NativeFpMode fp{};
    std::uint64_t sequence = 0;
    unsigned operations = 0;
    bool bufferCreateCanPass = true;
    Batch() {
        commands.reserve(CommandLimit);
        states.reserve(CommandLimit);
        // Default initialization leaves byte storage untouched, like reserve.
        // Byte-array new provides alignment for every supported payload type.
        bytes.reset(new std::byte[ByteLimit]);
    }
    void Reset() { commands.clear(); states.clear(); usedBytes=0; operations=0; bufferCreateCanPass=true; }
};
// Capture helpers preserve the complete native FP environment around clocks and I/O.
std::uint64_t CaptureTimestamp() {
    detail::ScopedNativeFpEnvironment saved;
    return perf::Timestamp();
}
bool SameCaptureContext(const perf::FrameContext& a, const perf::FrameContext& b) {
    return a.frame == b.frame && a.renderStamp == b.renderStamp && a.profile == b.profile &&
        a.flowState == b.flowState && a.reserved == b.reserved;
}
struct PacketCapture {
    perf::FrameContext first{}, last{}, actual{};
    std::uint64_t sequence = 0, lockBegin = 0, executeBegin = 0, executeEnd = 0, completionReady = 0;
    unsigned commands = 0, failures = 0, firstFailure = 0;
    bool mixed = false, unknown = false, ended = false, contextValid = false;
};
PacketCapture CapturePacket(const Batch& batch) {
    PacketCapture value;
    value.first = value.last = perf::CurrentFrame();
    value.sequence = batch.sequence;
    value.commands = static_cast<unsigned>(batch.commands.size());
    value.unknown = !value.first.frame;
    for (const auto& command : batch.commands) {
        if (command.operation != Operation::PerfContext) continue;
        const auto& a = command.arguments;
        const perf::FrameContext next{std::uint64_t{a[0]} | (std::uint64_t{a[1]} << 32),
            a[2], a[3], static_cast<std::uint32_t>(command.base)};
        if (!SameCaptureContext(value.last, next)) value.mixed = true;
        if (!next.frame) value.unknown = true;
        value.last = next;
    }
    return value;
}
static_assert(std::is_trivially_destructible_v<PacketCapture>);
// Keep packet payload initialization inside the capture-only call boundary.
__attribute__((noinline)) PacketCapture* BeginPacketCapture(void* storage, const Batch& batch) {
    return ::new (storage) PacketCapture(CapturePacket(batch));
}
void LogPacketCapture(const void* device, const PacketCapture& value) {
    detail::ScopedNativeFpEnvironment saved;
    const bool valid = value.lockBegin && value.executeBegin >= value.lockBegin &&
        value.executeEnd >= value.executeBegin && value.completionReady >= value.executeEnd;
    LogInfo("PERF_QUEUE_EXEC v=1 device=%p sequence=%llu ctx_first=%llu,%u,%u,%u ctx_last=%llu,%u,%u,%u ctx_actual=%llu,%u,%u,%u mixed=%u unknown=%u context_valid=%u lock_begin_ns=%llu execute_begin_ns=%llu execute_end_ns=%llu completion_ready_ns=%llu valid=%u commands=%u failures=%u first_failure=%u ended=%u clock=qpc_ns io=after_cpu_completion",
        device, static_cast<unsigned long long>(value.sequence),
        static_cast<unsigned long long>(value.first.frame), value.first.renderStamp, value.first.profile, value.first.flowState,
        static_cast<unsigned long long>(value.last.frame), value.last.renderStamp, value.last.profile, value.last.flowState,
        static_cast<unsigned long long>(value.actual.frame), value.actual.renderStamp, value.actual.profile, value.actual.flowState,
        value.mixed ? 1u : 0u, value.unknown ? 1u : 0u, value.contextValid ? 1u : 0u,
        static_cast<unsigned long long>(value.lockBegin), static_cast<unsigned long long>(value.executeBegin),
        static_cast<unsigned long long>(value.executeEnd), static_cast<unsigned long long>(value.completionReady),
        valid ? 1u : 0u, value.commands, value.failures, value.firstFailure, value.ended ? 1u : 0u);
}
struct WaitCapture {
    perf::FrameContext frame;
    std::uint64_t begin = 0, end = 0, completedAfter = 0;
};
static_assert(std::is_trivially_destructible_v<WaitCapture>);
__attribute__((noinline)) WaitCapture* BeginWaitCapture(void* storage) {
    return ::new (storage) WaitCapture{perf::CurrentFrame(), CaptureTimestamp(), 0, 0};
}
void LogQueueWait(const void* device, const perf::FrameContext& frame, unsigned reason,
                  std::uint64_t target, std::uint64_t before, std::uint64_t after,
                  std::uint64_t begin, std::uint64_t end) {
    detail::ScopedNativeFpEnvironment saved;
    LogInfo("PERF_QUEUE_WAIT v=1 device=%p frame=%llu stamp=%u requested_profile=%u flow=%u reason=%u target=%llu completed_before=%llu completed_after=%llu begin_ns=%llu end_ns=%llu valid=%u complete=%u clock=qpc_ns io=after_cpu_completion",
        device, static_cast<unsigned long long>(frame.frame), frame.renderStamp, frame.profile, frame.flowState, reason,
        static_cast<unsigned long long>(target), static_cast<unsigned long long>(before), static_cast<unsigned long long>(after),
        static_cast<unsigned long long>(begin), static_cast<unsigned long long>(end),
        begin && end >= begin ? 1u : 0u, after >= target ? 1u : 0u);
}
struct SharedDevice;
std::mutex registryMutex;
std::vector<std::weak_ptr<SharedDevice>> registry;

struct SharedDevice {
    std::unique_ptr<Device> backend;
    const std::string name;
    // Installed once before the first submitted image packet is published.
    std::atomic<unsigned long long>* imageUploadCounter = nullptr;
    const bool suppressIdenticalSamplers;
    // Producer-only registries validate handles without RTTI.
    std::unordered_set<Image*> images;
    // Producer-only positive validation cache; the registry remains authoritative.
    std::array<Image*,64> validatedImages{};
    static std::size_t ImageValidationSlot(Image* image) {
        return (reinterpret_cast<std::uintptr_t>(image)>>4)&63u;
    }
    std::unordered_set<Buffer*> buffers;
    std::unordered_set<Shader*> shaders;
    std::array<Image*, 32> textureBindings{};
    std::array<bool, 32> textureBindingsValid{};
    std::array<std::array<unsigned, 11>, 32> samplerBindingWords{};
    std::array<bool, 32> samplerBindingsValid{};
    std::array<Shader*, 2> shaderBindings{};
    bool shaderBindingsValid = false, layoutBindingValid = false;
    std::vector<VertexAttribute> layoutBinding;
    struct StreamBinding {
        Buffer* buffer = nullptr;
        unsigned offset = 0, stride = 0;
        bool valid = false;
    };
    std::array<StreamBinding,16> streamBindings{};
    Buffer* indexBinding = nullptr;
    bool indexBindingValid = false, indexBindingWide = false;
    void InvalidateBindings() {
        textureBindingsValid.fill(false);
        samplerBindingsValid.fill(false);
        shaderBindingsValid = layoutBindingValid = false;
        for (auto& binding : streamBindings) binding.valid = false;
        indexBindingValid = false;
    }
    std::array<std::unique_ptr<Batch>, BatchLimit> batches;
    Batch* producing = nullptr;
    // One producer owns submitted/producing; the worker returns a slot only
    // after resetting it and publishing completed. No slot changes ownership
    // until the corresponding sequence has been acquired by its next owner.
    std::uint64_t submitted = 0, lastBarrierSequence = 0;
    std::atomic<std::uint64_t> published{0}, completed{0};
    std::atomic<bool> workerWaiting{false}, producerWaiting{false};
    // Mutex/CV protect only sleeping and allocation snapshots. Neither side
    // holds this mutex while acquiring backendMutex.
    std::mutex backendMutex, mutex;
    std::condition_variable ready, progress;
    bool stopping = false;
    std::atomic<bool> failed{false};
    std::uint64_t imageBytes = 0, bufferBytes = 0;
    bool allocationAvailable = false;
    // Producer-only counters; clocks are read only for actual waits and Present.
    using Clock = std::chrono::steady_clock;
    Clock::time_point statisticsStarted = Clock::now();
    std::uint64_t frameCount = 0, commandCount = 0, batchCount = 0;
    std::uint64_t drainWaits = 0, backpressureWaits = 0, syncCreates = 0, queuedDeletes = 0;
    std::uint64_t fastBufferCreates = 0;
    double drainMilliseconds = 0, backpressureMilliseconds = 0, backendCreateMilliseconds = 0;
    std::array<double, static_cast<unsigned>(DrainReason::Count)> reasonMilliseconds{};
    perf::FrameContext perfFrame{};
    std::thread worker;

    SharedDevice(std::unique_ptr<Device> value, bool suppressSamplers)
        : backend(std::move(value)), name(backend->Name()),
          suppressIdenticalSamplers(suppressSamplers), worker([this] { Work(); }) {}
    ~SharedDevice() {
        Drain();
        { std::lock_guard lock(mutex); stopping = true; }
        ready.notify_one();
        worker.join();
        // Backend and its driver state are destroyed only after the worker exits.
    }
    void Publish() {
        if (!producing || producing->commands.empty()) return;
        commandCount += producing->operations;
        ++batchCount;
        producing->sequence = ++submitted;
        if (!producing->bufferCreateCanPass) lastBarrierSequence = submitted;
        producing = nullptr;
        // Sequential consistency pairs the publication and waiting flag with
        // the worker's flag/predicate checks: either it sees the packet before
        // sleeping or we take the sleep mutex before notifying it.
        published.store(submitted, std::memory_order_seq_cst);
        if (workerWaiting.load(std::memory_order_seq_cst)) {
            std::lock_guard lock(mutex);
            ready.notify_one();
        }
    }
    void WaitForCompletion(std::uint64_t target) {
        std::unique_lock lock(mutex);
        producerWaiting.store(true, std::memory_order_seq_cst);
        progress.wait(lock, [this, target] {
            return completed.load(std::memory_order_seq_cst) >= target;
        });
        producerWaiting.store(false, std::memory_order_seq_cst);
    }
    Batch& Prepare(std::size_t bytes) {
        // Sticky status must not split batches; compare the original masks
        // before masking exceptions for the native render worker.
        const auto fp = NativeFpMode::Capture().WithoutStatus();
        if (producing && (producing->commands.size()+producing->states.size() >= CommandLimit ||
            producing->usedBytes + bytes + alignof(std::max_align_t) > ByteLimit ||
            !(producing->fp == fp))) Publish();
        if (!producing) {
            if (submitted - completed.load(std::memory_order_acquire) == BatchLimit) {
                const auto started = Clock::now();
                ++backpressureWaits;
                WaitForCompletion(submitted - BatchLimit + 1);
                const auto elapsed = Clock::now() - started;
                backpressureMilliseconds += std::chrono::duration<double, std::milli>(elapsed).count();
                if (nfs::PerfCaptureEnabled()) perf::RecordBackpressure(perf::CurrentFrame(),
                    std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed).count());
            }
            auto& slot = batches[submitted % BatchLimit];
            if (!slot) slot = std::make_unique<Batch>();
            producing = slot.get();
            producing->fp = fp;
        }
        return *producing;
    }
    void AppendState(Batch& batch,const DrawStateCommand& state) {
        if(batch.commands.empty() || batch.commands.back().operation!=Operation::StatePacket) {
            auto& packet = batch.commands.emplace_back();
            packet.operation = Operation::StatePacket;
            packet.offset = batch.states.size();
        }
        batch.states.push_back(state);++batch.commands.back().count;
    }
    void Append(Batch& batch,const Command& command) {
        ++batch.operations;
        // Unknown operations are barriers, including target/clear/frame work
        // that can change a backend's readiness or synchronous create result.
        switch (command.operation) {
        case Operation::Texture: case Operation::Sampler: case Operation::State:
        case Operation::Layout: case Operation::Stream: case Operation::Index:
        case Operation::Shaders: case Operation::Uniforms:
        case Operation::Viewport: case Operation::Draw: case Operation::DrawIndexed:
        case Operation::Upload: case Operation::DeleteBuffer: case Operation::DeleteShader:
        case Operation::PerfContext:
            break;
        default: batch.bufferCreateCanPass = false; break;
        }
        if (command.operation == Operation::Upload && command.surfaces[0].image)
            batch.bufferCreateCanPass = false;
        batch.commands.push_back(command);
    }
    void Add(const Command& command) { auto& batch=Prepare(0);Append(batch,command); }
    void AddDraw(Operation operation, Primitive primitive, int base, unsigned first,
                 unsigned elements, unsigned minimumVertex = 0, unsigned vertices = 0) {
        auto& batch = Prepare(0);
        ++batch.operations;
        Command* command;
        if (!batch.commands.empty() && batch.commands.back().operation == Operation::StatePacket) {
            command = &batch.commands.back();
            // A fresh state packet has default draw fields. Fill only those
            // consumed by the draw, retaining its compact-state payload range.
            command->operation = operation == Operation::Draw ? Operation::StateDraw : Operation::StateDrawIndexed;
        } else {
            command = &batch.commands.emplace_back();
            command->operation = operation;
        }
        command->arguments[0] = static_cast<unsigned>(primitive);
        command->arguments[1] = first;
        command->arguments[2] = elements;
        command->arguments[3] = minimumVertex;
        command->arguments[4] = vertices;
        command->base = base;
    }
    // State setters already own the compact record consumed by the worker.
    // They neither change buffer-create barriers nor require a full command.
    void AddState(const DrawStateCommand& state) {
        auto& batch=Prepare(0);
        ++batch.operations;
        AppendState(batch,state);
    }
    template<class Record,class T>
    void StorePayload(Batch& batch,Record& record,std::span<const T> values) {
        static_assert(alignof(T) <= alignof(std::max_align_t));
        const std::size_t size = values.size_bytes();
        const auto offset = (batch.usedBytes + alignof(T) - 1) & ~(alignof(T) - 1);
        // Public oversized callers drain and forward synchronously. Retain a
        // checked boundary here so a future caller cannot overrun the fixed slab.
        if (offset > ByteLimit || size > ByteLimit - offset) std::terminate();
        // Preserve the old vector resize's deterministic alignment padding.
        if (offset != batch.usedBytes)
            std::memset(batch.bytes.get() + batch.usedBytes, 0, offset - batch.usedBytes);
        if (size) std::memcpy(batch.bytes.get() + offset, values.data(), size);
        batch.usedBytes = offset + size;
        record.offset = offset;
        record.count = values.size();
    }
    // Payload callers own a private record until this synchronous append ends.
    template<class T> void AddState(DrawStateCommand& state,std::span<const T> values) {
        auto& batch=Prepare(values.size_bytes());
        StorePayload(batch,state,values);
        ++batch.operations;
        AppendState(batch,state);
    }
    template<class T> void Add(Command& command, std::span<const T> values) {
        auto& batch = Prepare(values.size_bytes());
        StorePayload(batch,command,values);
        Append(batch,command);
    }
    template<class T> void Add(Command&& command, std::span<const T> values) {
        Add(command,values);
    }
    void Drain(DrainReason reason = DrainReason::Other,
               perf::BufferWaitSource source = perf::BufferWaitSource::Count) {
        Publish();
        const auto target = submitted;
        const auto completedBefore = completed.load(std::memory_order_acquire);
        if (completedBefore < target) {
            const auto started = Clock::now();
            ++drainWaits;
            const bool capture = nfs::PerfCaptureEnabled();
            alignas(WaitCapture) std::byte captureStorage[sizeof(WaitCapture)];
            WaitCapture* captured = nullptr;
            if (capture) captured = BeginWaitCapture(captureStorage);
            WaitForCompletion(target);
            if (capture) {
                captured->end = CaptureTimestamp();
                captured->completedAfter = completed.load(std::memory_order_acquire);
            }
            const auto ended = Clock::now();
            const auto duration = ended - started;
            const double elapsed = std::chrono::duration<double, std::milli>(duration).count();
            drainMilliseconds += elapsed;
            if (nfs::PerfCaptureEnabled()) {
                reasonMilliseconds[static_cast<unsigned>(reason)] += elapsed;
                perf::RecordQueue(perf::CurrentFrame(), static_cast<unsigned>(reason),
                    std::chrono::duration_cast<std::chrono::nanoseconds>(duration).count());
                if (reason == DrainReason::Buffer) perf::RecordBufferWait(perf::CurrentFrame(), source,
                    std::chrono::duration_cast<std::chrono::nanoseconds>(started.time_since_epoch()).count(),
                    std::chrono::duration_cast<std::chrono::nanoseconds>(ended.time_since_epoch()).count());
            }
            if (capture) LogQueueWait(this, captured->frame, static_cast<unsigned>(reason), target,
                completedBefore, captured->completedAfter, captured->begin, captured->end);
        }
    }
    void ReportFrame() {
        ++frameCount;
        const auto now = Clock::now();
        if (now - statisticsStarted < std::chrono::seconds(5)) return;
        const double frames = static_cast<double>(frameCount);
        if (nfs::PerfCaptureEnabled()) {
            LogInfo("Perf queue window: last_frame=%llu stamp=%u active_profile=%u flow=%u drain_ms/f other=%.3f present=%.3f readback=%.3f initialize=%.3f resize=%.3f image=%.3f buffer=%.3f shader=%.3f",
                static_cast<unsigned long long>(perfFrame.frame), perfFrame.renderStamp, perfFrame.profile, perfFrame.flowState,
                reasonMilliseconds[0]/frames, reasonMilliseconds[1]/frames, reasonMilliseconds[2]/frames,
                reasonMilliseconds[3]/frames, reasonMilliseconds[4]/frames, reasonMilliseconds[5]/frames,
                reasonMilliseconds[6]/frames, reasonMilliseconds[7]/frames);
            reasonMilliseconds.fill(0);
        }
        LogInfo("Threaded GPU queue: frames=%llu commands=%.1f/f batches=%.1f/f backpressure=%.3f ms/f drain=%.3f ms/f backpressure_waits=%llu drain_waits=%llu sync_creates=%llu queued_deletes=%llu fast_buffer_creates=%llu backend_create_wait=%.3f ms/f",
                static_cast<unsigned long long>(frameCount), commandCount / frames, batchCount / frames,
                backpressureMilliseconds / frames, drainMilliseconds / frames,
                static_cast<unsigned long long>(backpressureWaits), static_cast<unsigned long long>(drainWaits),
                static_cast<unsigned long long>(syncCreates), static_cast<unsigned long long>(queuedDeletes),
                static_cast<unsigned long long>(fastBufferCreates), backendCreateMilliseconds / frames);
        frameCount = commandCount = batchCount = drainWaits = backpressureWaits = syncCreates = queuedDeletes = 0;
        fastBufferCreates = 0;
        drainMilliseconds = backpressureMilliseconds = backendCreateMilliseconds = 0;
        statisticsStarted = now;
    }
    // Called only by the worker or while the producer owns a drained backend.
    void RefreshAllocation() {
        std::uint64_t images = 0, buffers = 0;
        const bool available = backend->AllocationBytes(images, buffers);
        std::lock_guard lock(mutex);
        imageBytes = images; bufferBytes = buffers; allocationAvailable = available;
    }
    bool AllocationSnapshot(std::uint64_t& images, std::uint64_t& buffers) {
        std::lock_guard lock(mutex);
        images = imageBytes; buffers = bufferBytes;
        return allocationAvailable;
    }
    void RejectHandle(const char* operation) {
        failed.store(true, std::memory_order_release);
        LogError("Threaded GPU rejected foreign resource (%s)", operation);
    }
    bool ConsumeFailure() {
        return failed.exchange(false, std::memory_order_acq_rel);
    }
    void Work() {
#ifndef _WIN32
#if defined(__i386__)
        nfs_linux_initialize_thread();
#endif
        pthread_setname_np(pthread_self(), "rockport-render");
#endif
        perf::BeginWorker();
        struct CaptureExit { ~CaptureExit() { perf::EndWorker(); } } captureExit;
        std::uint64_t sequence = 0;
        for (;;) {
            if (published.load(std::memory_order_seq_cst) == sequence) {
                std::unique_lock lock(mutex);
                workerWaiting.store(true, std::memory_order_seq_cst);
                ready.wait(lock, [this, sequence] {
                    return stopping || published.load(std::memory_order_seq_cst) != sequence;
                });
                workerWaiting.store(false, std::memory_order_seq_cst);
                if (stopping && published.load(std::memory_order_acquire) == sequence) return;
            }
            auto& batch = batches[sequence % BatchLimit];
            bool batchFailed = false;
            const bool capture = nfs::PerfCaptureEnabled();
            alignas(PacketCapture) std::byte capturedStorage[sizeof(PacketCapture)];
            PacketCapture* captured = nullptr;
            if (capture) {
                captured = BeginPacketCapture(capturedStorage, *batch);
                captured->lockBegin = CaptureTimestamp();
            }
            {
                std::lock_guard backendLock(backendMutex);
                detail::ScopedNativeFpEnvironment saved;
                batch->fp.WithMaskedExceptions().Apply();
                if (capture) captured->executeBegin = CaptureTimestamp();
                const auto result = backend->ExecuteCommands(batch->commands, {batch->bytes.get(), batch->usedBytes},batch->states);
                if (capture) {
                    captured->executeEnd = CaptureTimestamp();
                    captured->failures = result.failures;
                    captured->firstFailure = result.firstFailure;
                    captured->ended = result.ended;
                    captured->actual = perf::CurrentFrame();
                    captured->contextValid = SameCaptureContext(captured->last, captured->actual);
                    if (!captured->contextValid) captured->unknown = true;
                }
                if (result.imageUploadBytes)
                    imageUploadCounter->fetch_add(result.imageUploadBytes, std::memory_order_relaxed);
                if (result.ended) RefreshAllocation();
                batchFailed = result.failures != 0;
                if (batchFailed)
                    LogError("Threaded GPU batch failed (%u commands, first operation %u)",
                             result.failures, result.firstFailure);
            }
            if (batchFailed) failed.store(true, std::memory_order_release);
            sequence = batch->sequence;
            batch->Reset();
            if (capture) captured->completionReady = CaptureTimestamp();
            completed.store(sequence, std::memory_order_seq_cst);
            // The worker must not access this slot after returning it. The
            // producer can immediately recycle it without taking the mutex.
            if (producerWaiting.load(std::memory_order_seq_cst)) {
                std::lock_guard lock(mutex);
                progress.notify_one();
            }
            // Logging can delay the next packet, but never the completed packet's publication.
            if (capture) LogPacketCapture(this, *captured);
        }
    }
};

class ProxyImage final : public Image {
public:
    std::shared_ptr<SharedDevice> owner;
    std::unique_ptr<Image> owned;
    Image* real;
    ProxyImage(std::shared_ptr<SharedDevice> context, std::unique_ptr<Image> value)
        : Image(value->desc), owner(std::move(context)), owned(std::move(value)), real(owned.get()) { owner->images.insert(this); }
    ProxyImage(std::shared_ptr<SharedDevice> context, Image* value)
        : Image(value->desc), owner(std::move(context)), real(value) { owner->images.insert(this); }
    ~ProxyImage() override {
        auto& cached=owner->validatedImages[SharedDevice::ImageValidationSlot(this)];
        if (cached==this) cached=nullptr;
        owner->images.erase(this);
        owner->InvalidateBindings();
        if (owned) {
            Command c{Operation::DeleteImage}; c.surfaces[0].image = owned.get();
            owner->Add(c);
            ++owner->queuedDeletes;
            owned.release();
        }
    }
};
class ProxyBuffer final : public Buffer {
public:
    std::shared_ptr<SharedDevice> owner;
    std::unique_ptr<Buffer> real;
    ProxyBuffer(std::shared_ptr<SharedDevice> context, std::unique_ptr<Buffer> value)
        : Buffer(value->size), owner(std::move(context)), real(std::move(value)) { owner->buffers.insert(this); }
    ~ProxyBuffer() override {
        owner->buffers.erase(this);
        owner->InvalidateBindings();
        Command c{Operation::DeleteBuffer}; c.buffer = real.get();
        owner->Add(c);
        ++owner->queuedDeletes;
        real.release();
    }
};
class ProxyShader final : public Shader {
public:
    std::shared_ptr<SharedDevice> owner;
    std::unique_ptr<Shader> real;
    ProxyShader(std::shared_ptr<SharedDevice> context, std::unique_ptr<Shader> value)
        : Shader(value->stage), owner(std::move(context)), real(std::move(value)) { owner->shaders.insert(this); }
    ~ProxyShader() override {
        owner->shaders.erase(this);
        owner->InvalidateBindings();
        Command c{Operation::DeleteShader}; c.shaders[0] = real.get();
        owner->Add(c);
        ++owner->queuedDeletes;
        real.release();
    }
};

class ProxyOcclusionQuery final : public OcclusionQuery {
    std::shared_ptr<SharedDevice> owner;
    std::unique_ptr<OcclusionQuery> real;
public:
    ProxyOcclusionQuery(std::shared_ptr<SharedDevice> state,std::unique_ptr<OcclusionQuery> query)
        :owner(std::move(state)),real(std::move(query)) {}
    ~ProxyOcclusionQuery() override { owner->Drain(); real.reset(); }
    bool Begin() override { owner->Drain(); return real->Begin(); }
    bool End() override { owner->Drain(); return real->End(); }
    int Result(unsigned& samples) override { owner->Drain(); return real->Result(samples); }
};
class ThreadedDevice final : public Device {
    std::shared_ptr<SharedDevice> state_;
    std::unique_ptr<ProxyImage> backBuffer_;
    Surface backSurface_{};
    Image* Real(Image* image) const {
        if (!image) return nullptr;
        auto& cached=state_->validatedImages[SharedDevice::ImageValidationSlot(image)];
        if (cached!=image) {
            if (!state_->images.contains(image)) return nullptr;
            cached=image;
        }
        // Read the live backend handle only after validation, exactly as before.
        return static_cast<ProxyImage*>(image)->real;
    }
    Buffer* Real(Buffer* buffer) const {
        if (!buffer) return nullptr;
        return state_->buffers.contains(buffer) ? static_cast<ProxyBuffer*>(buffer)->real.get() : nullptr;
    }
    Shader* Real(Shader* shader) const {
        if (!shader) return nullptr;
        return state_->shaders.contains(shader) ? static_cast<ProxyShader*>(shader)->real.get() : nullptr;
    }
    Surface Real(Surface value) const { value.image = Real(value.image); return value; }
    void RefreshBackBuffer() {
        const auto real = state_->backend->BackBuffer();
        if (!real.image) { backBuffer_.reset(); backSurface_ = {}; return; }
        // Preserve proxy identity even if a failed resize keeps the same image.
        if (!backBuffer_ || backBuffer_->real != real.image)
            backBuffer_ = std::make_unique<ProxyImage>(state_, real.image);
        backBuffer_->desc = real.image->desc;
        backSurface_ = {backBuffer_.get(), real.level, real.layer};
    }
public:
    explicit ThreadedDevice(std::shared_ptr<SharedDevice> state) : state_(std::move(state)) {}
    void SetPerfContext(const perf::FrameContext& frame, perf::Pass pass) override {
        if (!nfs::PerfCaptureEnabled()) return;
        state_->perfFrame = frame;
        Command c{Operation::PerfContext};
        c.arguments[0] = static_cast<unsigned>(frame.frame);
        c.arguments[1] = static_cast<unsigned>(frame.frame >> 32);
        c.arguments[2] = frame.renderStamp; c.arguments[3] = frame.profile;
        c.arguments[4] = static_cast<unsigned>(pass); c.base = static_cast<int>(frame.flowState);
        state_->Add(c);
    }
    ~ThreadedDevice() override { state_->Drain(); backBuffer_.reset(); }
    bool Initialize(void* window, Extent size, bool vsync) override {
        state_->InvalidateBindings();
        state_->Drain(DrainReason::Initialize);
        const bool result = state_->backend->Initialize(window, size, vsync);
        RefreshBackBuffer();
        state_->RefreshAllocation();
        return result;
    }
    bool Resize(Extent size, bool vsync) override {
        state_->InvalidateBindings();
        state_->Drain(DrainReason::Resize);
        const bool result = state_->backend->Resize(size, vsync);
        RefreshBackBuffer();
        state_->RefreshAllocation();
        return result;
    }
    bool BeginFrame() override { state_->Add({Operation::Begin}); state_->Publish(); return true; }
    bool EndFrame() override { state_->Add({Operation::End}); state_->Publish(); return true; }
    bool Present() override {
        state_->Drain(DrainReason::Present);
        const bool result = state_->backend->Present();
        RefreshBackBuffer();
        state_->RefreshAllocation();
        const bool failed = state_->ConsumeFailure();
        state_->ReportFrame();
        return result && !failed;
    }
    Surface BackBuffer() override { return backSurface_; }
    std::unique_ptr<OcclusionQuery> CreateOcclusionQuery() override {
        state_->Drain();
        auto query=state_->backend->CreateOcclusionQuery();
        return query?std::make_unique<ProxyOcclusionQuery>(state_,std::move(query)):nullptr;
    }
    std::unique_ptr<Image> CreateImage(const ImageDesc& desc) override {
        ++state_->syncCreates;
        state_->Drain(DrainReason::Image);
        auto value = state_->backend->CreateImage(desc);
        return value ? std::make_unique<ProxyImage>(state_, std::move(value)) : nullptr;
    }
    bool Upload(Image& image, unsigned level, unsigned layer, const void* bytes, unsigned pitch) override {
        auto* real = Real(&image); if (!real) return false;
        state_->Drain(DrainReason::Image);
        return state_->backend->Upload(*real, level, layer, bytes, pitch);
    }
    bool SubmitImageUpload(Image& image, unsigned level, unsigned layer, const void* bytes,
                           unsigned pitch, std::atomic<unsigned long long>& completedBytes) override {
        auto* real = Real(&image);
        if (!real) return false;
        const auto& d = image.desc;
        if (!bytes || d.size.width != 256 || d.size.height != 1 || d.format != Format::BGRA8 ||
            d.levels != 1 || d.layers != 1 || d.samples != 1 || d.depth != 1 || d.target ||
            level || layer || pitch != 1024) return false;
        auto& proxy = static_cast<ProxyImage&>(image);
        if (!proxy.owned ||
            (state_->imageUploadCounter && state_->imageUploadCounter != &completedBytes)) return false;
        if (!state_->imageUploadCounter) state_->imageUploadCounter = &completedBytes;
        Command command{Operation::Upload};
        command.surfaces[0] = {real,level,layer};
        command.arguments[0] = level; command.arguments[1] = layer; command.arguments[2] = pitch;
        state_->Add(command,std::span<const std::byte>{static_cast<const std::byte*>(bytes),1024});
        return true;
    }
    bool Readback(Surface surface, void* bytes, unsigned pitch) override {
        if (surface.image && !Real(surface.image)) return false;
        state_->Drain(DrainReason::Readback);
        return state_->backend->Readback(Real(surface), bytes, pitch);
    }
    bool BeginReadback(Surface surface, void* bytes, unsigned pitch) override {
        if (surface.image && !Real(surface.image)) return false;
        state_->Drain(DrainReason::Readback);
        return state_->backend->BeginReadback(Real(surface),bytes,pitch);
    }
    bool FinishReadback() override {
        // Publish independent draws before the backend seals their submission.
        state_->Drain(DrainReason::Readback);
        const bool complete=state_->backend->FinishReadback();
        return complete && !state_->failed.load(std::memory_order_acquire);
    }
    bool Copy(Surface from, const Rect* source, Surface to, const Rect* destination, bool linear) override {
        if ((from.image && !Real(from.image)) || (to.image && !Real(to.image))) return false;
        Command c{Operation::Copy}; c.surfaces[0] = Real(from); c.surfaces[1] = Real(to);
        c.arguments[0] = source != nullptr; c.arguments[1] = destination != nullptr; c.arguments[2] = linear;
        if (source) c.rectangles[0] = *source;
        if (destination) c.rectangles[1] = *destination;
        state_->Add(c); return true;
    }
    std::unique_ptr<Buffer> CreateBuffer(std::size_t size) override {
        ++state_->syncCreates;
        if (state_->backend->CanCreateBufferAheadOfCommands() &&
            (!state_->producing || state_->producing->bufferCreateCanPass)) {
            std::unique_lock backendLock(state_->backendMutex, std::defer_lock);
            if (!backendLock.try_lock()) {
                const auto started = SharedDevice::Clock::now();
                backendLock.lock();
                const auto ended = SharedDevice::Clock::now();
                const auto elapsed = ended - started;
                state_->backendCreateMilliseconds += std::chrono::duration<double, std::milli>(elapsed).count();
                if (nfs::PerfCaptureEnabled()) {
                    perf::RecordQueue(perf::CurrentFrame(), static_cast<unsigned>(DrainReason::Buffer),
                        std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed).count());
                    perf::RecordBufferWait(perf::CurrentFrame(), perf::BufferWaitSource::CreateBufferMutex,
                        std::chrono::duration_cast<std::chrono::nanoseconds>(started.time_since_epoch()).count(),
                        std::chrono::duration_cast<std::chrono::nanoseconds>(ended.time_since_epoch()).count());
                }
            }
            const bool barriersComplete = state_->completed.load(std::memory_order_acquire) >=
                                          state_->lastBarrierSequence;
            if (barriersComplete) {
                ++state_->fastBufferCreates;
                auto value = state_->backend->CreateBuffer(size);
                return value ? std::make_unique<ProxyBuffer>(state_, std::move(value)) : nullptr;
            }
        }
        state_->Drain(DrainReason::Buffer, perf::BufferWaitSource::CreateBufferDrain); auto value = state_->backend->CreateBuffer(size);
        return value ? std::make_unique<ProxyBuffer>(state_, std::move(value)) : nullptr;
    }
    bool Upload(Buffer& buffer, std::size_t offset, std::span<const std::byte> bytes) override {
        auto* real = Real(&buffer);
        if (!real || offset > buffer.size || bytes.size() > buffer.size - offset) return false;
        // One backend upload must remain one version change; splitting it could
        // change snapshot promotion. Large uploads use the synchronous fallback.
        if (bytes.size() > ByteLimit || offset > std::numeric_limits<unsigned>::max()) {
            state_->Drain(DrainReason::Buffer, perf::BufferWaitSource::UploadFallbackDrain); return state_->backend->Upload(*real, offset, bytes);
        }
        Command c{Operation::Upload}; c.buffer = real; c.arguments[0] = static_cast<unsigned>(offset);
        state_->Add(c, bytes); return true;
    }
    std::unique_ptr<Shader> CreateShader(const ShaderDesc& desc) override {
        ++state_->syncCreates;
        state_->Drain(DrainReason::Shader); auto value = state_->backend->CreateShader(desc);
        return value ? std::make_unique<ProxyShader>(state_, std::move(value)) : nullptr;
    }
    void SetTarget(Surface colour, Surface depth) override {
        Command c{Operation::Target}; c.surfaces[0] = Real(colour); c.surfaces[1] = Real(depth);
        if ((colour.image && !c.surfaces[0].image) || (depth.image && !c.surfaces[1].image)) {
            state_->RejectHandle("SetTarget"); return;
        }
        state_->Add(c);
    }
    void SetViewport(const gpu::Viewport& viewport) override {
        Command c{Operation::Viewport}; c.viewport = viewport; state_->Add(c);
    }
    bool Clear(unsigned flags, unsigned colour, float depth, unsigned stencil) override {
        Command c{Operation::Clear}; c.arguments[0] = flags; c.arguments[1] = colour;
        c.arguments[2] = stencil; c.depth = depth; state_->Add(c); return true;
    }
    bool ClearRectangles(std::span<const Rect> rectangles, unsigned flags, unsigned colour, float depth, unsigned stencil) override {
        if (rectangles.size_bytes() > ByteLimit) {
            state_->Drain(); return state_->backend->ClearRectangles(rectangles, flags, colour, depth, stencil);
        }
        Command c{Operation::ClearRectangles}; c.arguments[0] = flags; c.arguments[1] = colour;
        c.arguments[2] = stencil; c.depth = depth; state_->Add(c, rectangles); return true;
    }
    bool IsTextureBindingCurrent(unsigned stage, Image* image) const override {
        return stage < state_->textureBindings.size() && state_->textureBindingsValid[stage] &&
            state_->textureBindings[stage] == image;
    }
    void SetTexture(unsigned stage, Image* image) override {
        // Preserve backend validation for unknown slots, including repeated ones.
        const unsigned slot = stage < 32 ? stage : 32;
        // These are producer proxy identities. Every proxy deletion invalidates
        // bindings before queuing destruction, including address reuse.
        if (slot < state_->textureBindings.size() && state_->textureBindingsValid[slot] &&
            state_->textureBindings[slot] == image) return;
        DrawStateCommand c{Operation::Texture}; c.arguments[0] = stage; c.objects[0] = Real(image);
        if (image && !c.objects[0]) { state_->RejectHandle("SetTexture"); return; }
        if (slot < state_->textureBindings.size()) {
            state_->textureBindings[slot] = image;
            state_->textureBindingsValid[slot] = true;
        }
        state_->AddState(c);
    }
    void SetSampler(unsigned stage, const SamplerDesc& sampler) override {
        if (state_->suppressIdenticalSamplers && stage < state_->samplerBindingWords.size()) {
            const auto words = SamplerWords(sampler);
            if (state_->samplerBindingsValid[stage] && state_->samplerBindingWords[stage] == words) return;
            DrawStateCommand c{Operation::Sampler}; c.arguments[0] = stage;
            state_->AddState(c, std::span<const SamplerDesc>(&sampler, 1));
            // Publish the producer shadow only after the command has been queued.
            state_->samplerBindingWords[stage] = words;
            state_->samplerBindingsValid[stage] = true;
            return;
        }
        DrawStateCommand c{Operation::Sampler}; c.arguments[0] = stage;
        state_->AddState(c, std::span<const SamplerDesc>(&sampler, 1));
    }
    void SetPipelineState(const PipelineState& state) override {
        DrawStateCommand c{Operation::State};
        state_->AddState(c, std::span<const PipelineState>(&state, 1));
    }
    void SetVertexLayout(std::span<const VertexAttribute> attributes) override {
        const auto sameAttribute = [](const VertexAttribute& a, const VertexAttribute& b) {
            return a.stream == b.stream && a.offset == b.offset && a.location == b.location &&
                   a.components == b.components && a.type == b.type && a.normalized == b.normalized && a.bgra == b.bgra;
        };
        if (state_->layoutBindingValid && std::equal(attributes.begin(), attributes.end(),
                state_->layoutBinding.begin(), state_->layoutBinding.end(), sameAttribute)) return;
        state_->layoutBinding.assign(attributes.begin(), attributes.end());
        state_->layoutBindingValid = true;
        if (attributes.size_bytes() > ByteLimit) {
            state_->Drain(); state_->backend->SetVertexLayout(attributes); return;
        }
        DrawStateCommand c{Operation::Layout};
        state_->AddState(c, attributes);
    }
    void SetVertexStream(unsigned stream, Buffer* buffer, unsigned offset, unsigned stride) override {
        if (stream < state_->streamBindings.size()) {
            const auto& binding = state_->streamBindings[stream];
            if (binding.valid && binding.buffer == buffer &&
                binding.offset == offset && binding.stride == stride &&
                (!buffer || offset <= buffer->size)) return;
        }
        DrawStateCommand c{Operation::Stream}; c.objects[0] = Real(buffer);
        if (buffer && !c.objects[0]) { state_->RejectHandle("SetVertexStream"); return; }
        if (stream < state_->streamBindings.size()) {
            auto& binding = state_->streamBindings[stream];
            if (!buffer || offset <= buffer->size) {
                binding = {buffer,offset,stride,true};
            } else binding.valid = false;
        }
        c.arguments[0] = stream;
        c.arguments[1] = offset; c.arguments[2] = stride; state_->AddState(c);
    }
    void SetIndexBuffer(Buffer* buffer, bool wide) override {
        if (state_->indexBindingValid && state_->indexBinding == buffer &&
            state_->indexBindingWide == wide) return;
        DrawStateCommand c{Operation::Index}; c.objects[0] = Real(buffer);
        if (buffer && !c.objects[0]) { state_->RejectHandle("SetIndexBuffer"); return; }
        state_->indexBinding = buffer; state_->indexBindingWide = wide;
        state_->indexBindingValid = true;
        c.arguments[0] = wide; state_->AddState(c);
    }
    void SetShaders(Shader* vertex, Shader* fragment) override {
        const std::array<Shader*, 2> binding{vertex,fragment};
        if (state_->shaderBindingsValid && state_->shaderBindings == binding) return;
        DrawStateCommand c{Operation::Shaders}; c.objects[0] = Real(vertex); c.objects[1] = Real(fragment);
        if ((vertex && !c.objects[0]) || (fragment && !c.objects[1])) {
            state_->RejectHandle("SetShaders"); return;
        }
        state_->shaderBindings = binding;
        state_->shaderBindingsValid = true;
        state_->AddState(c);
    }
    void SetUniforms(Stage stage, std::span<const std::byte> bytes) override {
        if(bytes.size()>ByteLimit){state_->Drain();state_->backend->SetUniforms(stage,bytes);return;}
        DrawStateCommand c{Operation::Uniforms};c.arguments[0]=static_cast<unsigned>(stage);state_->AddState(c,bytes);
    }
    bool DrawIndexed(Primitive primitive, int base, unsigned first, unsigned indices) override {
        state_->AddDraw(Operation::DrawIndexed, primitive, base, first, indices); return true;
    }
    bool DrawIndexedRange(Primitive primitive, int base, unsigned first, unsigned indices,
                          unsigned minimumVertex, unsigned vertices) override {
        state_->AddDraw(Operation::DrawIndexed, primitive, base, first, indices, minimumVertex, vertices); return true;
    }
    bool Draw(Primitive primitive, unsigned first, unsigned vertices) override {
        state_->AddDraw(Operation::Draw, primitive, 0, first, vertices); return true;
    }
    bool SupportsAuxiliaryColourTarget() const override {
        // Capability fields are immutable after the ordered initialization.
        return state_->backend->SupportsAuxiliaryColourTarget();
    }
    bool DrawWithAuxiliaryColourTarget(Surface auxiliary, Primitive primitive,
                                      unsigned first, unsigned vertices) override {
        if(!SupportsAuxiliaryColourTarget() || !auxiliary.image)return false;
        const auto real=Real(auxiliary);
        if(!real.image){state_->RejectHandle("DrawWithAuxiliaryColourTarget");return false;}
        Command c{Operation::DrawAuxiliaryColour};c.surfaces[0]=real;
        c.arguments[0]=static_cast<unsigned>(primitive);c.arguments[1]=first;c.arguments[2]=vertices;
        // This ordered standalone command follows all pending compact state;
        // the backend restores the ordinary target before subsequent commands.
        state_->Add(c);return true;
    }
    bool AllocationBytes(std::uint64_t& images, std::uint64_t& buffers) const override {
        // Overlay statistics describe the latest completed backend point. Reading
        // them must not finish scene recording before the overlay is produced.
        return state_->AllocationSnapshot(images, buffers);
    }
    const char* Name() const override { return state_->name.c_str(); }
};
}  // namespace

std::unique_ptr<Device> CreateThreadedDevice(std::unique_ptr<Device> backend, bool suppressIdenticalSamplers) {
    if (!backend) return {};
    auto shared = std::make_shared<SharedDevice>(std::move(backend), suppressIdenticalSamplers);
    {
        std::lock_guard lock(registryMutex);
        std::erase_if(registry, [](const auto& entry) { return entry.expired(); });
        registry.emplace_back(shared);
    }
    LogInfo("Threaded GPU command worker enabled: %s, %u batches, %u commands/%u bytes per batch",
            shared->name.c_str(), static_cast<unsigned>(BatchLimit),
            static_cast<unsigned>(CommandLimit), static_cast<unsigned>(ByteLimit));
    return std::make_unique<ThreadedDevice>(std::move(shared));
}
void DrainThreadedDevices() {
    std::vector<std::shared_ptr<SharedDevice>> devices;
    {
        std::lock_guard lock(registryMutex);
        for (const auto& entry : registry) if (auto device = entry.lock()) devices.push_back(std::move(device));
    }
    for (const auto& device : devices) {
        if (nfs::PerfCaptureEnabled()) device->Add(Command{Operation::PerfCheckpoint});
        device->Drain();
    }
}
}  // namespace nfs::platform::render::gpu
