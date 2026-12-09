#include "game/thread/system_mutex.h"
#include "game/file/bfile_system.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "game/thread/timers.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/opaque.h"

namespace nfs::file {
unsigned THREAD_yield(unsigned milliseconds);
namespace {
void NFS_THISCALL DestroyFileHandle(void* node) {
    static_cast<BFile*>(node)->Destroy();
}

void NFS_THISCALL ReleaseFileHandleRing(containers::RingLinks* ring) {
    ring->DrainPooled(&DestroyFileHandle, reinterpret_cast<memory::ObjPool**>(kPool));
}

containers::RingLinks* NFS_THISCALL ReleaseFileRequestRing(containers::RingLinks* ring) {
    ring->ClearPooled(reinterpret_cast<memory::ObjPool**>(kPool));
    return ring;
}

void ReleaseOpenFileHandles() {
    ReleaseFileHandleRing(reinterpret_cast<containers::RingLinks*>(OpenFileHandles()));
}

void ReleasePendingFileRequests() {
    ReleaseFileRequestRing(reinterpret_cast<containers::RingLinks*>(PendingFileRequests()));
}

void ReleaseCompletedFileRequests() {
    ReleaseFileRequestRing(reinterpret_cast<containers::RingLinks*>(CompletedFileRequests()));
}

int InitializeOpenFileHandles() {
    containers::RingLinks::InitializeSentinel(reinterpret_cast<containers::RingLinks*>(OpenFileHandles()));
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseOpenFileHandles);
}

int InitializePendingFileRequests() {
    containers::RingLinks::InitializeSentinel(
        reinterpret_cast<containers::RingLinks*>(PendingFileRequests()));
    return runtime::ExitRegistry::RegisterAtExit(&ReleasePendingFileRequests);
}

int InitializeCompletedFileRequests() {
    containers::RingLinks::InitializeSentinel(
        reinterpret_cast<containers::RingLinks*>(CompletedFileRequests()));
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseCompletedFileRequests);
}

constinit thread::SystemMutex requestMutex{};

int AddWords(int value, unsigned amount) {
    return static_cast<int>(static_cast<unsigned>(value) + amount);
}
struct OpenOperation {
    void* allocation;
    const char* path;
    int mode;
    BFile* result;
    volatile bool releaseAllocation;
};
void ConstructFile(void* payload) {
    auto& operation = *static_cast<OpenOperation*>(payload);
    BFile* file = nullptr;
    if (operation.allocation != nullptr) {
        file = BFile::Construct(operation.allocation, operation.path, operation.mode);
    } else {
        // The original reads length through null on pool exhaustion.
        file = ::nfs::Opaque<BFile*>(nullptr);
    }
    // Original65f6f2 reads length before disarming state0 at65f6f7.
    const int length = *static_cast<volatile int*>(&file->length);
    operation.releaseAllocation = false;
    __asm__ volatile("" : : : "memory");
    if (length >= 0) {
        operation.result = file;
        return;
    }
    file->Destroy();
    (*kPool)->ReleaseObject(file);
    operation.result = nullptr;
}
void ReleaseFailedConstruction(void* payload) {
    auto& operation = *static_cast<OpenOperation*>(payload);
    if (operation.releaseAllocation) {
        // Funclet87a130 ->64d550 frees only raw storage from the CURRENT pool.
        // Neither constructor nor destructor has its own native cleanup state.
        (*kPool)->ReleaseObject(operation.allocation);
    }
}
}  // namespace

thread::SystemMutex& BFileSystem::RequestMutex() {
    return requestMutex;
}

BFile* BFileSystem::Open(const char* path, int mode, unsigned /*unread*/) {
    memory::SlotPool* const pool = Initialize();
    void* const allocation = pool->Allocate();
    OpenOperation operation{allocation, path, mode, nullptr, true};
    platform::RunWithRuntimeCleanup(ConstructFile, ReleaseFailedConstruction, &operation);
    return operation.result;
}

void BFileSystem::Close(BFile* file) {
    if (file == nullptr) {
        return;
    }
    if (file->pending > 0) {
        file->orphan = 1;
        return;
    }
    file->Destroy();
    (*kPool)->ReleaseObject(file);
}

int BFileSystem::PendingRequests() { return *kPendingTotal; }

void BFileSystem::ServiceCompletions() {
    ListNode* const sentinel = CompletedFileRequests();
    auto& mutex = RequestMutex();
    mutex.Lock();
    for (ListNode* node = sentinel->next; node != sentinel; node = sentinel->next) {
        auto* const request = reinterpret_cast<BFileRequest*>(node);
        ListNode* const next = node->next;
        ListNode* const prev = node->prev;
        prev->next = next;
        next->prev = prev;
        BFile* const file = request->file;
        file->pending = AddWords(file->pending, ~0u);
        *kPendingTotal = AddWords(*kPendingTotal, ~0u);
        file->CacheBackend();
        const bool release = file->orphan != 0 && file->pending == 0;
        if (request->done != nullptr) {
            mutex.Unlock();
            request->done(request->context);
            mutex.Lock();
        }
        (*kPool)->ReleaseObject(request);
        if (release) {
            file->Destroy();
            (*kPool)->ReleaseObject(file);
        }
    }
    mutex.Unlock();
}

void BFileSystem::Wait(BFile* file) {
    for (;;) {
        if (*kPendingTotal != 0) {
            ::nfs::thread::ServiceTimers();
            ServiceCompletions();
        }
        const int pending = file != nullptr ? file->pending : *kPendingTotal;
        if (pending == 0) {
            return;
        }
        THREAD_yield(8u);
    }
}

bool BFileSystem::IsIdle(BFile* file) {
    if (*kPendingTotal != 0) {
        ::nfs::thread::ServiceTimers();
        ServiceCompletions();
    }
    return file != nullptr ? file->pending == 0 : *kPendingTotal == 0;
}

void* Open_65f680(void* name, unsigned mode, unsigned unread) {
    return BFileSystem::Open(static_cast<const char*>(name), static_cast<int>(mode), unread);
}
void Drain_65e930() { BFileSystem::ServiceCompletions(); }
int PendingRequests() { return BFileSystem::PendingRequests(); }
}  // namespace nfs::file

NFS_BIND_CODE(0x0065f680, nfs::file::Open_65f680);
NFS_DIAGNOSTIC_CODE(0x0065f680, nfs::file::Open_65f680);
NFS_BIND_CODE(0x0065e930, nfs::file::Drain_65e930);
NFS_DIAGNOSTIC_CODE(0x0065e930, nfs::file::Drain_65e930);
NFS_BIND_CODE(0x0064d5d0, nfs::file::PendingRequests);
NFS_DIAGNOSTIC_CODE(0x0064d5d0, nfs::file::PendingRequests);

NFS_BIND_CODE(0x0065c9a0, nfs::file::ReleaseFileHandleRing);
NFS_DIAGNOSTIC_CODE(0x0065c9a0, nfs::file::ReleaseFileHandleRing);
NFS_BIND_CODE(0x0065db10, nfs::file::ReleaseFileRequestRing);
NFS_DIAGNOSTIC_CODE(0x0065db10, nfs::file::ReleaseFileRequestRing);
NFS_BIND_CODE(0x00886f60, nfs::file::InitializeOpenFileHandles);
NFS_DIAGNOSTIC_CODE(0x00886f60, nfs::file::InitializeOpenFileHandles);
NFS_BIND_CODE(0x00886f80, nfs::file::InitializePendingFileRequests);
NFS_DIAGNOSTIC_CODE(0x00886f80, nfs::file::InitializePendingFileRequests);
NFS_BIND_CODE(0x00886fa0, nfs::file::InitializeCompletedFileRequests);
NFS_DIAGNOSTIC_CODE(0x00886fa0, nfs::file::InitializeCompletedFileRequests);
