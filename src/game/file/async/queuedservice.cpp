#include "core/original_data/shared/objects.h"
#include "game/audio/original_data/split_record_addresses.h"
#include "core/original_data/dead/objects.h"
#include "game/file/original_data/objects.h"
#include "game/file/async/queued_file_service.h"
#include "game/file/archives/decompression_queue.h"
#include "game/file/archives/archive_decode_cohort.h"
#include "game/file/async/queued_file_internal.h"
#include "game/file/async/queuedfilebundle.h"
#include "game/file/bfile_system.h"
#include "game/file/file_storage.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "game/input/replay/session.h"
#include "game/memory/allocation/heap.h"
#include "game/string/string.h"
#include "game/thread/timers.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include <new>

namespace nfs::memory {
void* OpenNamedPool_4662e0(unsigned size, unsigned count, const char* name, unsigned flags);
}
namespace nfs::file { unsigned THREAD_yield(unsigned milliseconds); }
namespace nfs::string { int bMatchNameWithWildcard(const char*, const char*); }
namespace nfs::stl { void NFS_THISCALL SortPass_462830(void*, int (*)(void*, void*)); }

namespace nfs::file {
using namespace queued_detail;

namespace {
constexpr int kActiveFileNameCapacity = 100;
alignas(8) constinit char activeFileName[kActiveFileNameCapacity]{};

char* ActiveFileName() {
    return activeFileName;
}

memory::SlotPool*& RequestPoolStorage() {
    return *reinterpret_cast<memory::SlotPool**>(NFS_AT_INT(bss_00925900));
}
}  // namespace

unsigned QueuedFileService::SetPriorityThreshold(unsigned threshold) {
    static_cast<volatile int&>(QueuedFilePriorityThreshold()) = static_cast<int>(threshold);
    return threshold;
}

memory::SlotPool*& QueuedFileService::RequestPoolSlot() {
    return RequestPoolStorage();
}

memory::SlotPool* QueuedFileService::RequestPool() {
    return RequestPoolSlot();
}

memory::SlotPool* QueuedFileService::InitializeRequestPool() {
    // The shared request/bundle pool uses the queued-record stride. Publish
    // only after OpenNamedPool returns, including its native null reply.
    auto* const pool = static_cast<memory::SlotPool*>(memory::OpenNamedPool_4662e0(
        sizeof(QueuedFile), 0xc8u,
        reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A8A10)), 0u));
    RequestPoolSlot() = pool;
    return pool;
}
namespace {
void NFS_THISCALL DestroyQueuedRequest(void* node) {
    static_cast<QueuedFile*>(node)->Destroy();
}

void NFS_THISCALL ReleaseQueuedFileRing(containers::RingLinks* ring) {
    ring->DrainPooled(&DestroyQueuedRequest,
        reinterpret_cast<memory::ObjPool**>(&RequestPoolStorage()));
}

void ReleasePendingQueue() {
    ReleaseQueuedFileRing(reinterpret_cast<containers::RingLinks*>(PendingSentinel()));
}

void ReleaseRunningQueue() {
    ReleaseQueuedFileRing(reinterpret_cast<containers::RingLinks*>(RunningSentinel()));
}

int InitializePendingQueue() {
    containers::RingLinks::InitializeSentinel(
        reinterpret_cast<containers::RingLinks*>(PendingSentinel()));
    return runtime::ExitRegistry::RegisterAtExit(&ReleasePendingQueue);
}

int InitializeRunningQueue() {
    containers::RingLinks::InitializeSentinel(
        reinterpret_cast<containers::RingLinks*>(RunningSentinel()));
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseRunningQueue);
}

void ServiceCompleted() {
    if (BFileSystem::PendingRequests() != 0) {
        thread::ServiceTimers();
        BFileSystem::ServiceCompletions();
    }
}
struct Construction {
    QueuedFile* allocation;
    void* destination;
    const char* name;
    int offset;
    int length;
    unsigned done;
    void* context;
    const QueuedFileOptions* options;
    bool armed;
};
void Construct(void* payload) {
    auto& build = *static_cast<Construction*>(payload);
    QueuedFile::Construct(build.allocation, build.destination, build.name,
        build.offset, build.length, build.done, build.context, build.options);
    build.armed = false;
}
void CleanupConstruction(void* payload) {
    auto& build = *static_cast<Construction*>(payload);
    if (build.armed) Pool()->ReleaseObject(build.allocation);
}
QueuedFile* Create(void* destination, const char* name, unsigned offset,
    unsigned bytes, unsigned done, void* context, const QueuedFileOptions* options) {
    auto* const record = static_cast<QueuedFile*>(Pool()->Allocate());
    // The existing queue API traps on exhaustion before publishing a null link.
    if (record == nullptr) __builtin_trap();
    Construction build{record, destination, name, static_cast<int>(offset),
        static_cast<int>(bytes), done, context, options, true};
    // EH87a1b0/87a1d0 free only the raw slot when ctor6609f0 fails.
    platform::RunWithRuntimeCleanup(Construct, CleanupConstruction, &build);
    return record;
}
}

void QueuedFileService::Queue(void* destination, const char* name, unsigned offset,
    unsigned bytes, unsigned done, void* context, const QueuedFileOptions* options) {
    QueueCompatibility(destination, name, offset, bytes, done, context, options);
}
unsigned QueuedFileService::QueueCompatibility(void* destination, const char* name,
    unsigned offset, unsigned bytes, unsigned done, void* context,
    const QueuedFileOptions* options) {
    return QueueWithCallbacks(destination, name, offset, bytes,
        {reinterpret_cast<decltype(ReadCallbacks::direct)>(done),
         reinterpret_cast<decltype(ReadCallbacks::queued)>(done)}, context, options);
}
unsigned QueuedFileService::QueueWithCallbacks(void* destination, const char* name,
    unsigned offset, unsigned bytes, ReadCallbacks callbacks, void* context,
    const QueuedFileOptions* options) {
    if (string::bMatchNameWithWildcard(
        reinterpret_cast<const char*>(NFS_AT_INT(copSpeechArchivePattern)), name) != 0) {
        BFile* const file = BFileSystem::Open(name, 1, 1);
        if (file == nullptr) return 0;
        file->position = static_cast<int>(offset);
        if (file->length >= 0) {
            file->QueueRead(destination, static_cast<int>(bytes),
                callbacks.direct, context);
        }
        const int pending = file->pending;
        if (pending > 0) {
            file->orphan = 1;
            return static_cast<unsigned>(pending);
        }
        file->Destroy();
        auto* const pool = *kPool;
        pool->ReleaseObject(file);
        // 463ca0 leaves its pool argument in EAX; 660f6f propagates it.
        return reinterpret_cast<unsigned>(pool);
    }
    QueuedFile* const file = Create(destination, name, offset, bytes,
        reinterpret_cast<unsigned>(callbacks.queued), context, options);
    Append(Pending(), PendingSentinel(), file);
    return reinterpret_cast<unsigned>(file);
}
QueuedFile* QueuedFileService::QueueWithExtra(void* destination, const char* name,
    unsigned offset, unsigned bytes, unsigned done, void* context,
    unsigned extra, const QueuedFileOptions* options) {
    QueuedFile* const file = Create(destination, name, offset, bytes, done, context, options);
    file->SetExtra(extra);
    Append(Pending(), PendingSentinel(), file);
    return file;
}
int QueuedFileService::IsBusy() {
    if (Global<int>(NFS_AT_INT(bss_0092590C)) != 0) return 1;
    return Pending().next != PendingSentinel() ? 1 : 0;
}
void QueuedFileService::BlockWhileBusy() {
    for (;;) {
        CheckCallbacks();
        StartLoads();
        if (!IsBusy()) return;
        THREAD_yield(8);
    }
}
void QueuedFileService::CheckCallbacks() {
    ServiceCompleted();
    if (Global<int>(NFS_AT_INT(bss_0092590C)) == 0) return;
    ArchiveDecodeCohort::Prepare(Running().next, RunningSentinel());
    QueuedFile* const file = Running().next;
    int state = file->state;
    if (Global<unsigned char>(NFS_AT_INT(data_008F8160)) != 0) {
        if (replay::CurrentSession().IsPlaying()) {
            state = static_cast<int>(replay::CurrentSession().Read(4, 6));
            if (state != 1 && file->state == 1) {
                do {
                    THREAD_yield(8);
                    ServiceCompleted();
                } while (file->state == 1);
            }
        } else if (replay::CurrentSession().IsRecording()) {
            replay::CurrentSession().Record(static_cast<unsigned>(state), 4, 6);
        }
    }
    if (state == 2) {
        Unlink(file);
        Global<int>(NFS_AT_INT(bss_0092590C)) = Add(Global<int>(NFS_AT_INT(bss_0092590C)), ~0u);
        if (file->bytesRead != file->length) {
            file->state = 0;
            Append(Pending(), PendingSentinel(), file);
            return;
        }
        file->CallDoneCallback(0);
        file->Destroy();
        Pool()->ReleaseObject(file);
        return;
    }
    if (state == 3) {
        Unlink(file);
        Global<int>(NFS_AT_INT(bss_0092590C)) = Add(Global<int>(NFS_AT_INT(bss_0092590C)), ~0u);
        file->CallDoneCallback(1);
        file->Destroy();
        Pool()->ReleaseObject(file);
    }
}

void QueuedFileService::StartLoads() {
    int running = Global<int>(NFS_AT_INT(bss_0092590C));
    auto room = [](int active) {
        return static_cast<int>(static_cast<unsigned>(ResourceDecompressionQueue::ReadCursor()) -
            static_cast<unsigned>(ResourceDecompressionQueue::WriteCursor()) + static_cast<unsigned>(active));
    };
    if (room(running) >= 3) return;
    for (;;) {
        QueuedFile* const pending = PendingSentinel();
        if (Pending().next == pending) return;
        stl::SortPass_462830(&Pending(), &QueuedFile::ComparePriority);
        if (Global<int>(NFS_AT_INT(bss_0092590C)) > 0) {
            QueuedFile* const head = Pending().next;
            if (str::Compare(head->name, ActiveFileName()) != 0) return;
        }
        if (Global<int>(NFS_AT_INT(data_008F8168)) != 0) {
            auto* const group = static_cast<QueuedFileBundle*>(Pool()->Allocate());
            if (group != nullptr) {
                QueuedFileBundle::Construct(group);
            }
            QueuedFile* entry = Pending().next;
            while (entry != pending) {
                if (!group->TryAdd(entry)) break;
                entry = entry->link.next;
            }
            if (group->count < 2) {
                group->Delete(1u);
            } else {
                group->BeginRead();
                int taken = 0;
                while (taken < group->count) {
                    QueuedFile* const held = group->files[taken];
                    Unlink(held);
                    ++taken;
                }
            }
        }
        QueuedFile* const head = Pending().next;
        if (head->priority < QueuedFilePriorityThreshold()) {
            if (Global<int>(NFS_AT_INT(bss_0092590C)) != 0) return;
            const int missed = Global<int>(NFS_AT_INT(bss_009258F8));
            Global<int>(NFS_AT_INT(bss_009258F8)) = Add(missed, 1);
            if (missed > 10) SetPriorityThreshold(0);
            return;
        }
        Global<int>(NFS_AT_INT(bss_009258F8)) = 0;
        str::CopyBounded(ActiveFileName(), head->name, kActiveFileNameCapacity);
        head->BeginRead();
        Unlink(head);
        Append(Running(), RunningSentinel(), head);
        running = Add(Global<int>(NFS_AT_INT(bss_0092590C)), 1);
        const int available = room(running);
        Global<int>(NFS_AT_INT(bss_0092590C)) = running;
        if (available >= 3) return;
    }
}
}  // namespace nfs::file

NFS_BIND_CODE(0x0064ce60, nfs::file::QueuedFileService::InitializeRequestPool);
NFS_DIAGNOSTIC_CODE(0x0064ce60, nfs::file::QueuedFileService::InitializeRequestPool);

NFS_BIND_CODE(0x0065c920, nfs::file::ReleaseQueuedFileRing);
NFS_DIAGNOSTIC_CODE(0x0065c920, nfs::file::ReleaseQueuedFileRing);
NFS_BIND_CODE(0x00886ee0, nfs::file::InitializePendingQueue);
NFS_DIAGNOSTIC_CODE(0x00886ee0, nfs::file::InitializePendingQueue);
NFS_BIND_CODE(0x00886f00, nfs::file::InitializeRunningQueue);
NFS_DIAGNOSTIC_CODE(0x00886f00, nfs::file::InitializeRunningQueue);

NFS_BIND_CODE(0x0064cb90, nfs::file::QueuedFileService::SetPriorityThreshold);
NFS_DIAGNOSTIC_CODE(0x0064cb90, nfs::file::QueuedFileService::SetPriorityThreshold);
