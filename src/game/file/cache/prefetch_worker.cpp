#include "game/thread/thread_handle.h"
#include "game/thread/event.h"
#include "game/thread/system_mutex.h"
#include "game/file/file_allocator.h"
#include "game/file/cache/prefetch_worker.h"
#include "game/file/filesystem/record_queue.h"
#include "game/thread/timers.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "platform/threads.h"

namespace nfs::file {
unsigned THREAD_yield(unsigned milliseconds);
}

namespace nfs::file {
PrefetchWorker& PrefetchWorker::Current() {
    static constinit PrefetchWorker worker{};
    return worker;
}
unsigned PrefetchWorker::SetThreadRunning(unsigned run) const {
    void* const handle = thread.handle;
    if (run != 0u) return platform::ResumeThread(handle);
    return platform::SuspendThread(handle);
}
PrefetchFile* PrefetchFileQueue::Pop() {
    return reinterpret_cast<PrefetchFile*>(FileRecordQueue::PopFront(FileRecordQueue::Borrow(this)));
}
void PrefetchFileQueue::Clear() {
    FileRecordQueue::ClearLinks(FileRecordQueue::Borrow(this));
}
void PrefetchFileQueue::Insert(PrefetchFile* file, int priority) {
    PrefetchFile* previous = nullptr;
    for (PrefetchFile* at = head; at != nullptr; at = at->next) {
        if (at->priority > priority) {
            if (previous == nullptr) {
                file->next = head;
                ++count;
                head = file;
                if (file->next == nullptr) tail = file;
            } else {
                if (previous->next == nullptr) tail = file;
                file->next = previous->next;
                previous->next = file;
                ++count;
            }
            return;
        }
        previous = at;
    }
    FileRecordQueue::PushBack(FileRecordQueue::Borrow(this), FileRecordQueue::BorrowLink(file));
}
void PrefetchWorker::ReleaseBlock(void* block) {
    FileAllocator::Release(block);
}
int PrefetchWorker::Status() const {
    return awake != 0 ? 2 : 1;
}
void PrefetchWorker::Pause() {
    pause = 1;
}
int PrefetchWorker::Wake() {
    awake = 1;
    return ::nfs::thread::Event::Signal(event);
}
int PrefetchWorker::Run() {
    ::nfs::thread::Event::Wait(event);
    for (;;) {
        awake = 1;
        if (quit != 0) {
            DiskFileCache::Flush();
            return 0;
        }
        while (pause == 0) {
            PrefetchFile* const file = queued.Pop();
            if (file == nullptr) break;
            DiskFileCache::Store(file->name, nullptr, 0, 200u);
            ReleaseBlock(file);
        }
        DiskFileCache::Flush();
        pause = 0;
        awake = 0;
        if (quit != 0) return 0;
        ::nfs::thread::Event::Wait(event);
    }
}
void PrefetchWorker::Stop() {
    quit = 1;
    if (awake != 0) pause = 1;
    else ::nfs::thread::Event::Signal(event);
    // This polarity is intentional: 0x7ef153 loops while the answer is zero.
    while (!::nfs::thread::ThreadHandle::HasStopped(&thread)) {
        ::nfs::thread::ServiceTimers();
        THREAD_yield(10u);
    }
    ::nfs::thread::ThreadHandle::TerminateAndClose(&thread);
    ::nfs::thread::Event::Close(event);
    for (;;) {
        PrefetchFile* const file = queued.Pop();
        if (file == nullptr) break;
        ReleaseBlock(file);
    }
    lock.Destroy();
    unk_1a = 0;
    cacheEnabled = 0;
    DiskFileCache::Flush();
    ReleaseBlock(cache);
    cache = nullptr;
}

void FileShutdown_7ef153() { PrefetchWorker::Current().Stop(); }
int FileThread_7ef80a() { return PrefetchWorker::Current().Run(); }
int AwakeState_7eed3d() { return PrefetchWorker::Current().Status(); }
void Release_7eed4a() { PrefetchWorker::Current().Pause(); }
int Signal_7eed52() { return PrefetchWorker::Current().Wake(); }
unsigned SetPrefetchThreadRunning(unsigned run) {
    return PrefetchWorker::Current().SetThreadRunning(run);
}
}  // namespace nfs::file

NFS_BIND_CODE(0x006c1410, nfs::file::SetPrefetchThreadRunning);
NFS_DIAGNOSTIC_CODE(0x006c1410, nfs::file::SetPrefetchThreadRunning);
NFS_BIND_CODE(0x007ef153, nfs::file::FileShutdown_7ef153);
NFS_DIAGNOSTIC_CODE(0x007ef153, nfs::file::FileShutdown_7ef153);
NFS_BIND_CODE(0x007ef80a, nfs::file::FileThread_7ef80a);
NFS_DIAGNOSTIC_CODE(0x007ef80a, nfs::file::FileThread_7ef80a);
NFS_BIND_CODE(0x007eed3d, nfs::file::AwakeState_7eed3d);
NFS_DIAGNOSTIC_CODE(0x007eed3d, nfs::file::AwakeState_7eed3d);
NFS_BIND_CODE(0x007eed4a, nfs::file::Release_7eed4a);
NFS_DIAGNOSTIC_CODE(0x007eed4a, nfs::file::Release_7eed4a);
NFS_BIND_CODE(0x007eed52, nfs::file::Signal_7eed52);
NFS_DIAGNOSTIC_CODE(0x007eed52, nfs::file::Signal_7eed52);
