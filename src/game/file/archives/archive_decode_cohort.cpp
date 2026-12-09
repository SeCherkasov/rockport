#include "game/file/archives/archive_decode_cohort.h"
#include "game/file/archives/block_decompression.h"
#include "game/file/archives/compressed_block_format.h"
#include "game/file/archives/resource_file.h"
#include "game/file/archives/stream_entry_transfer.h"
#include "game/file/async/queuedfile.h"
#include "game/file/original_data/objects.h"
#include "platform/runtime_cleanup.h"
#include "platform/fixed_task_pool.h"
#include "platform/win32/render_fp_environment.h"
#include "core/fill.h"

#include <atomic>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <optional>
#include <new>
#include <thread>

namespace nfs::file {
namespace {
constexpr unsigned kSlots = 8;
constexpr unsigned kMinimumOutput = 64u * 1024u;
constexpr unsigned kJobBytes = 8u * 1024u * 1024u;
constexpr unsigned kTotalBytes = 32u * 1024u * 1024u;
constinit std::atomic<bool> shutDown{false};
constinit std::atomic<unsigned> activeJobs{0};

unsigned Skip() {
    return *reinterpret_cast<const volatile unsigned*>(NFS_AT(bss_0092592C));
}
bool Span(const void* data, unsigned bytes) {
    return data && bytes <= ~reinterpret_cast<unsigned>(data);
}
bool Overlap(const void* first, unsigned a, const void* second, unsigned b) {
    const auto x = reinterpret_cast<unsigned>(first), y = reinterpret_cast<unsigned>(second);
    return x < y + b && y < x + a;
}
enum class State { Empty, Preparing, Queued, Running, Done, Consuming };
struct Job {
    State state = State::Empty;
    unsigned generation = 0;
    const void* owner = nullptr;
    const QueuedFile* request = nullptr;
    const void* source = nullptr;
    unsigned inputBytes = 0, outputBytes = 0, skip = 0, decoded = 0;
    unsigned char* storage = nullptr;
    bool valid = false, resource = false, discarded = false;
};
struct Candidate {
    const QueuedFile* request;
    const void* owner;
    const void* source;
    unsigned inputBytes, outputBytes;
    bool resource;
};

bool ReadyInput(const QueuedFile& request) {
    return request.state == 2 && request.length >= static_cast<int>(CompressedBlockHeader::kSize) &&
        request.bytesRead == request.length && request.context &&
        Span(request.destination, static_cast<unsigned>(request.length));
}
bool HasReadyPair(const QueuedFile* first, const QueuedFile* sentinel) {
    unsigned ready = 0;
    // Match Prepare's lookahead exactly. This conservative preflight reads no
    // resource/header bytes and leaves full eligibility to Inspect.
    for (unsigned scanned = 0; first != sentinel && scanned < kSlots;
         first = first->link.next, ++scanned) {
        if (ReadyInput(*first) && ++ready == 2) return true;
    }
    return false;
}

bool Inspect(const QueuedFile& request, Candidate& candidate) {
    if (!ReadyInput(request)) return false;
    const auto& header = *static_cast<const CompressedBlockHeader*>(request.destination);
    unsigned output;
    bool resource;
    if (request.hasExtra == 0 &&
        request.done == reinterpret_cast<unsigned>(&ResourceFile::CompleteRead)) {
        const auto& file = *static_cast<const ResourceFile*>(request.context);
        if ((file.flags & 8u) == 0 || file.loaded || file.pending_reads != 1 ||
            file.data != request.destination || file.size != static_cast<unsigned>(request.length)) return false;
        output = header.plainBytes;
        resource = true;
    } else if (request.hasExtra != 0 &&
        request.done == reinterpret_cast<unsigned>(&StreamEntryTransfer::Complete)) {
        const auto* slot = reinterpret_cast<const StreamingRequestSlot*>(request.extra);
        const auto& entry = *static_cast<const StreamEntryPrefix*>(request.context);
        if (!slot || !slot->owner || slot->outstanding == 0 ||
            (entry.flags & 0x31u) != 0x11u || entry.references == 0 ||
            entry.byte_count != static_cast<unsigned>(request.length)) return false;
        const unsigned alignment = *static_cast<const unsigned*>(slot->owner);
        const unsigned raw = reinterpret_cast<unsigned>(entry.data);
        if (!raw || !alignment || (alignment & (alignment - 1u)) ||
            alignment > 0x7fffffffu || raw > ~0u - (alignment - 1u) ||
            ((raw + alignment - 1u) & ~(alignment - 1u)) !=
                reinterpret_cast<unsigned>(request.destination)) return false;
        output = entry.field_0C;
        resource = false;
    } else return false;
    const unsigned input = static_cast<unsigned>(request.length);
    if (output < kMinimumOutput || output > kJobBytes || input > kJobBytes - output) return false;
    switch (header.tag) {
    case CompressedBlockTag::Huffman:
        if (header.version != CompressedBlockHeader::kVersion || header.plainBytes < kMinimumOutput ||
            header.plainBytes > output ||
            header.storedLength > input - CompressedBlockHeader::kSize || Skip() > 31u) return false;
        break;
    case CompressedBlockTag::Jdlz:
        if (header.version != CompressedBlockHeader::kJdlzVersion || header.plainBytes < kMinimumOutput ||
            header.plainBytes > output ||
            header.storedLength < CompressedBlockHeader::kJdlzPrefixBytes ||
            header.storedLength > input) return false;
        break;
    case CompressedBlockTag::Comp:
        if (header.formatWord == CompressedBlockHeader::kCompRawMode ||
            header.storedLength < CompressedBlockHeader::kSize || header.storedLength > input) return false;
        break;
    default: return false; // A raw copy cannot amortize speculative copies.
    }
    candidate = {&request, request.context, request.destination, input, output, resource};
    return true;
}

void Decode(Job& job) {
    const auto& header = *reinterpret_cast<const CompressedBlockHeader*>(job.storage);
    auto* const output = job.storage + job.inputBytes;
    int result = 0;
    switch (header.tag) {
    case CompressedBlockTag::Huffman:
        result = HuffmanDecoder::DecodeBoundedWithSkip(job.storage + CompressedBlockHeader::kSize,
            header.storedLength, output, job.outputBytes, job.skip);
        job.valid = result >= 0 && static_cast<unsigned>(result) == header.plainBytes;
        break;
    case CompressedBlockTag::Jdlz:
        result = JdlzDecoder::Decode(job.storage, output);
        job.valid = result > 0 && static_cast<unsigned>(result) == header.plainBytes;
        break;
    case CompressedBlockTag::Comp:
        result = static_cast<int>(CompDecoder::DecodeBounded(job.storage, job.inputBytes,
                                                           output, job.outputBytes));
        job.valid = result > 0;
        break;
    default: break;
    }
    job.decoded = static_cast<unsigned>(result);
}

struct Executor {
    std::mutex mutex;
    Job jobs[kSlots];
    unsigned bytes = 0, generation = 0;
    const std::thread::id owner = std::this_thread::get_id();
    std::optional<platform::ComputeTaskGroup> group;
    Job* dispatched[kSlots]{};
    unsigned dispatchedCount = 0;

    bool IsOwner() const { return owner == std::this_thread::get_id(); }
    static void Work(void* value, unsigned index) {
        auto& executor = *static_cast<Executor*>(value);
        auto& job = *executor.dispatched[index];
        {
            std::lock_guard lock(executor.mutex);
            if (job.state != State::Queued) return;
            job.state = State::Running;
        }
        Decode(job); // Only immutable private input and this job's output.
        {
            std::lock_guard lock(executor.mutex);
            job.state = State::Done;
        }
    }
    bool Start(Job* const* prepared, unsigned count) {
        if (group || !IsOwner()) return false;
        group.emplace();
        // Speculation requires actual background capacity. Owner-only execution
        // retains the original decoder at its original callback boundary.
        if (!*group || group->ParticipantCount() < 2) {
            group.reset();
            return false;
        }
        {
            std::lock_guard lock(mutex);
            dispatchedCount = count;
            for (unsigned i = 0; i < count; ++i) {
                dispatched[i] = prepared[i];
                prepared[i]->state = State::Queued;
            }
        }
        if (group->Submit(count, Work, this)) return true;
        {
            std::lock_guard lock(mutex);
            for (unsigned i = 0; i < count; ++i) prepared[i]->state = State::Preparing;
            dispatchedCount = 0;
        }
        group.reset();
        return false;
    }
    void Finish() {
        // Cancel/join precedes clearing borrowed job pointers on native
        // unwind too. Skipped jobs remain available only as scalar fallback.
        group.reset();
        std::lock_guard lock(mutex);
        for (unsigned i = 0; i < dispatchedCount; ++i) {
            auto& job = *dispatched[i];
            if (job.state != State::Done) {
                job.valid = false;
                job.state = State::Done;
            }
            dispatched[i] = nullptr;
        }
        dispatchedCount = 0;
        for (auto& job : jobs)
            if (job.discarded && job.state == State::Done) Release(job);
    }
    void Join() {
        if (!group || !IsOwner()) return;
        platform::RunWithRuntimeCleanup([](void* value) {
            static_cast<Executor*>(value)->group->Wait();
        }, [](void* value) {
            static_cast<Executor*>(value)->Finish();
        }, this);
    }
    void Release(Job& job) {
        if (job.state == State::Empty) return;
        bytes -= job.inputBytes + job.outputBytes;
        std::free(job.storage);
        job = {};
        activeJobs.fetch_sub(1, std::memory_order_relaxed);
    }
    void Cancel(const void* key, bool request) {
        bool matches = false;
        {
            std::lock_guard lock(mutex);
            if (!IsOwner()) {
                // Private bytes stay pinned until the owner joins. The decoder
                // owns valid outside this mutex; cancellation uses its own bit.
                for (auto& job : jobs)
                    if (job.state != State::Empty && (request ? job.request == key : job.owner == key)) {
                        job.discarded = true;
                        job.request = nullptr;
                    }
                return;
            }
            for (const auto& job : jobs)
                if (job.state != State::Empty && (request ? job.request == key : job.owner == key))
                    matches = true;
        }
        if (!matches) return;
        Join();
        std::lock_guard lock(mutex);
        for (auto& job : jobs) {
            if (job.state == State::Empty || (request ? job.request != key : job.owner != key)) continue;
            // Consuming is owner-only and cannot re-enter through integer copies.
            Release(job);
        }
    }
};
void ArmShutdown() {
    struct Latch {
        ~Latch() { shutDown.store(true, std::memory_order_relaxed); }
    };
    // Registered after the compute pool: public calls stop before its teardown.
    static Latch latch;
}
Executor& Pool() {
    // This sidecar intentionally outlives static destructors. The shared pool's
    // destructor stops/joins its workers while these job records and mutex still
    // exist, even if process exit runs on a thread other than their owner.
    // Owner consumption/cancellation releases storage normally; at most the
    // existing 32 MiB outstanding budget remains for OS teardown at process exit.
    alignas(Executor) static unsigned char storage[sizeof(Executor)];
    static Executor* const executor = ::new (storage) Executor;
    return *executor;
}

struct Preparation {
    Executor& executor;
    QueuedFile* first;
    const QueuedFile* sentinel;
    Job* prepared[kSlots]{};
    unsigned count = 0;
    bool published = false, dispatchAttempted = false;
    std::optional<platform::render::detail::ScopedNativeFpEnvironment> environment{};
};
bool ExclusiveInput(const Candidate& candidate, const Preparation& preparation) {
    auto* other = preparation.first;
    // The shared queued request/bundle pool contains 0xc8 records. A longer
    // ring has no proven ownership bound and cannot be speculated upon.
    for (unsigned checked = 0; other != preparation.sentinel && checked < 0xc8u;
         ++checked, other = other->link.next) {
        if (other == candidate.request || other->length <= 0) continue;
        const unsigned bytes = static_cast<unsigned>(other->length);
        if (!Span(other->destination, bytes) || Overlap(candidate.source,
            candidate.inputBytes, other->destination, bytes)) return false;
    }
    return other == preparation.sentinel;
}
void CleanupPreparation(void* value) {
    auto& preparation = *static_cast<Preparation*>(value);
    if (!preparation.published) {
        if (preparation.dispatchAttempted) preparation.executor.Finish();
        std::lock_guard lock(preparation.executor.mutex);
        for (unsigned i = 0; i < preparation.count; ++i)
            preparation.executor.Release(*preparation.prepared[i]);
    }
    preparation.environment.reset();
}
void Prepare(void* value) {
    auto& preparation = *static_cast<Preparation*>(value);
    preparation.environment.emplace();
    auto& executor = preparation.executor;
    Candidate candidates[kSlots];
    unsigned count = 0, scanned = 0;
    for (auto* request = preparation.first;
         request != preparation.sentinel && scanned < kSlots; request = request->link.next, ++scanned) {
        Candidate candidate;
        if (!Inspect(*request, candidate)) continue;
        if (!ExclusiveInput(candidate, preparation)) continue;
        bool independent = true;
        for (unsigned i = 0; i < count; ++i)
            if (candidates[i].owner == candidate.owner || Overlap(candidates[i].source,
                candidates[i].inputBytes, candidate.source, candidate.inputBytes)) independent = false;
        { std::lock_guard lock(executor.mutex);
          for (const auto& job : executor.jobs)
              if (job.state != State::Empty && (job.owner == candidate.owner ||
                  job.request == candidate.request || Overlap(job.source, job.inputBytes,
                      candidate.source, candidate.inputBytes))) independent = false;
        }
        if (independent) candidates[count++] = candidate;
    }
    if (count < 2 || executor.group || !executor.IsOwner()) return;
    for (unsigned i = 0; i < count; ++i) {
        const auto& candidate = candidates[i];
        Job* slot = nullptr;
        { std::lock_guard lock(executor.mutex);
          if (executor.generation == ~0u || candidate.inputBytes + candidate.outputBytes >
              kTotalBytes - executor.bytes) continue;
          for (auto& job : executor.jobs) if (job.state == State::Empty) { slot = &job; break; }
          if (!slot) continue;
          *slot = {State::Preparing, ++executor.generation, candidate.owner, candidate.request,
              candidate.source, candidate.inputBytes, candidate.outputBytes, Skip(), 0, nullptr,
              false, candidate.resource};
          executor.bytes += candidate.inputBytes + candidate.outputBytes;
          activeJobs.fetch_add(1, std::memory_order_relaxed);
          preparation.prepared[preparation.count++] = slot;
        }
        // No owner lock spans allocation or a possibly faulting source copy.
        slot->storage = static_cast<unsigned char*>(std::malloc(candidate.inputBytes + candidate.outputBytes));
        if (!slot->storage) {
            std::lock_guard lock(executor.mutex);
            executor.Release(*slot);
            --preparation.count;
            continue;
        }
        CopyBlock(slot->storage, candidate.source, candidate.inputBytes);
    }
    if (preparation.count < 2) return;
    preparation.dispatchAttempted = true;
    preparation.published = executor.Start(preparation.prepared, preparation.count);
}

struct Consumption {
    Executor& executor;
    const void* owner;
    const void* source;
    unsigned sourceBytes;
    void* destination;
    unsigned destinationBytes;
    unsigned decoded = 0;
    bool valid = false;
    Job* job = nullptr;
    std::optional<platform::render::detail::ScopedNativeFpEnvironment> environment{};
};
void Consume(void* value) {
    auto& consumption = *static_cast<Consumption*>(value);
    if (!consumption.executor.IsOwner()) return;
    consumption.environment.emplace();
    bool matches = false;
    {
        std::lock_guard lock(consumption.executor.mutex);
        for (const auto& job : consumption.executor.jobs)
            if (job.state != State::Empty && job.owner == consumption.owner) matches = true;
    }
    if (!matches) return;
    consumption.executor.Join();
    { std::lock_guard lock(consumption.executor.mutex);
      for (auto& job : consumption.executor.jobs) if (job.state != State::Empty && job.owner == consumption.owner) {
          if (job.state != State::Done) return;
          if (job.discarded) { consumption.executor.Release(job); return; }
          consumption.job = &job;
          job.state = State::Consuming;
          break;
      }
    }
    if (!consumption.job) return;
    const auto& job = *consumption.job;
    if (!job.valid || job.source != consumption.source || job.inputBytes != consumption.sourceBytes ||
        job.outputBytes > consumption.destinationBytes ||
        !Span(consumption.destination, consumption.destinationBytes) ||
        Overlap(consumption.source, consumption.sourceBytes, consumption.destination,
                consumption.destinationBytes) ||
        ((*reinterpret_cast<const CompressedBlockHeader*>(job.storage)).tag == CompressedBlockTag::Huffman &&
            job.skip != Skip())) return;
    if (std::memcmp(consumption.source, job.storage, job.inputBytes) != 0) return;
    CopyBlock(consumption.destination, job.storage + job.inputBytes, job.decoded);
    consumption.decoded = job.decoded;
    consumption.valid = true;
}
void CleanupConsumption(void* value) {
    auto& consumption = *static_cast<Consumption*>(value);
    if (consumption.job) {
        std::lock_guard lock(consumption.executor.mutex);
        consumption.executor.Release(*consumption.job);
    }
    consumption.environment.reset();
}
}  // namespace

void ArchiveDecodeCohort::Prepare(QueuedFile* first, const QueuedFile* sentinel) {
    if (shutDown.load(std::memory_order_relaxed)) return;
    if (first == sentinel || first->link.next == sentinel) return;
    if (!HasReadyPair(first, sentinel)) return;
    // Construct the compute pool before registering the archive shutdown latch.
    // The process-lifetime sidecar remains valid throughout the final pool join.
    std::optional<platform::render::detail::ScopedNativeFpEnvironment> environment;
    struct Startup {
        QueuedFile* first;
        const QueuedFile* sentinel;
        decltype(environment)* held;
    } startup{first, sentinel, &environment};
    platform::RunWithRuntimeCleanup([](void* value) {
        auto& startup = *static_cast<Startup*>(value);
        startup.held->emplace();
        platform::ComputeTaskGroup bootstrap;
        bootstrap.WithGroup([&] {
            if (!bootstrap) return false;
            ArmShutdown();
            auto& executor = Pool();
            if (!executor.IsOwner()) return false;
            Preparation preparation{executor, startup.first, startup.sentinel};
            platform::RunWithRuntimeCleanup(file::Prepare, CleanupPreparation, &preparation);
            return true;
        });
    }, [](void* value) {
        static_cast<Startup*>(value)->held->reset();
    }, &startup);
}
bool ArchiveDecodeCohort::Consume(const void* owner, const void* source, unsigned sourceBytes,
                                void* destination, unsigned destinationBytes, unsigned& decoded) {
    if (!owner || !activeJobs.load(std::memory_order_relaxed) ||
        shutDown.load(std::memory_order_relaxed)) return false;
    auto& executor = Pool();
    Consumption consumption{executor, owner, source, sourceBytes, destination, destinationBytes};
    platform::RunWithRuntimeCleanup(file::Consume, CleanupConsumption, &consumption);
    if (consumption.valid) decoded = consumption.decoded;
    return consumption.valid;
}
void ArchiveDecodeCohort::BeforeCallback(const QueuedFile* request, int cancelled) {
    if (!activeJobs.load(std::memory_order_relaxed) || shutDown.load(std::memory_order_relaxed)) return;
    if (cancelled || request->hasExtra != 0 || request->done !=
        reinterpret_cast<unsigned>(&ResourceFile::CompleteRead)) {
        // Stream callbacks consume their own result before this request dies.
        if (cancelled) CancelRequest(request);
        return;
    }
    auto& executor = Pool();
    std::lock_guard lock(executor.mutex);
    for (auto& job : executor.jobs)
        if (job.state != State::Empty && job.resource && job.request == request &&
            job.owner == request->context)
            job.request = nullptr;
}
void ArchiveDecodeCohort::CancelOwner(const void* owner) {
    if (owner && activeJobs.load(std::memory_order_relaxed) &&
        !shutDown.load(std::memory_order_relaxed)) Pool().Cancel(owner, false);
}
void ArchiveDecodeCohort::CancelRequest(const QueuedFile* request) {
    if (request && activeJobs.load(std::memory_order_relaxed) &&
        !shutDown.load(std::memory_order_relaxed)) Pool().Cancel(request, true);
}
}  // namespace nfs::file
