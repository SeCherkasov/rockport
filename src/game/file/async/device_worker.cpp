#include "game/file/filesystem/platform_settings.h"
#include "game/thread/thread_launcher.h"
#include "game/thread/event.h"
#include "game/thread/system_mutex.h"
#include "game/file/filesystem/system.h"
#include "game/file/filesystem/file_driver.h"
#include "game/file/async/operation.h"
#include "core/hook.h"
#include "platform/threads.h"
#include "core/opaque.h"
#include "core/preserve.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file {
namespace {
void* SystemLock() {
    return FileSystem::Current()->operationLock;
}
}
int FileDeviceWorker::Execute(Job* job, unsigned priority, void* request) {
    if (running == 0) Start();
    ::nfs::thread::SystemMutex::Lock(completionLock);
    const unsigned saved = static_cast<unsigned>(priorityLimit);
    priorityLimit = static_cast<int>(priority);
    const int result = job(priority, request);
    priorityLimit = static_cast<int>(saved);
    ::nfs::thread::Event::Signal(workEvent);
    ::nfs::thread::SystemMutex::Unlock(completionLock);
    return result;
}
void FileDeviceWorker::Start() {
    ::nfs::thread::SystemMutex::Lock(SystemLock());
    ::nfs::thread::SystemMutex::Initialize(queueLock);
    current = nullptr;
    ::nfs::thread::Event::Create(workEvent);
    completionEvent = ::nfs::platform::CreateEvent(nullptr, 1, 0, nullptr);
    ::nfs::thread::SystemMutex::Initialize(completionLock);
    auto* const owner = static_cast<FileDriver*>(driver);
    priorityLimit = 0xff;
    owner->Start();
    ::nfs::thread::ThreadLauncher::Start(threadRecord, reinterpret_cast<void*>(&Run),
                              this, threadStartOption,
                              FileSettings().deviceThreadStackSize, 1);
    ::nfs::platform::WaitForObject(completionEvent, 0xffffffffu);
    ::nfs::platform::ResetEvent(completionEvent);
    ::nfs::thread::SystemMutex::Unlock(SystemLock());
}
int FileDeviceWorker::Run(FileDeviceWorker* worker) {
    worker->running = 1;
    ::nfs::platform::SetEvent(worker->completionEvent);
    if (worker->stop == 0) {
        do {
            ::nfs::thread::SystemMutex::Lock(worker->queueLock);
            FileOperation* const operation = worker->pending.head;
            worker->current = nullptr;
            if (operation != nullptr &&
                static_cast<int>(FileOperation::ReadPriority(operation)) <= worker->priorityLimit) {
                worker->current = worker->pending.PopFront();
            }
            ::nfs::thread::SystemMutex::Unlock(worker->queueLock);
            if (worker->current == nullptr) {
                ::nfs::thread::Event::Wait(worker->workEvent);
                continue;
            }
            // The selected head, rather than a later read of worker->current, is used
            // across device callbacks, matching the queue's ownership contract.
            if (operation->failed != 1) {
                operation->Run(worker);
            }
            if (operation->finished == 0) {
                continue;
            }
            ::nfs::thread::SystemMutex::Lock(worker->queueLock);
            worker->completed.PushFront(operation);
            worker->current = nullptr;
            ::nfs::thread::SystemMutex::Unlock(worker->queueLock);
            const int status = FileOperation::HasFailed(operation) != 0u
                ? -1 : operation->finished;
            operation->completion(reinterpret_cast<void*>(operation->handle), status,
                                  operation->user);
            ::nfs::platform::SetEvent(worker->completionEvent);
        } while (worker->stop == 0);
    }
    worker->running = 0;
    return 0;
}
namespace {
void StartDeviceWorker(FileDeviceWorker* worker) { worker->Start(); }
}
// The native start entry receives its worker in ESI.
NFS_TAKE_ESI_CDECL_R(0, void, StartDeviceWorkerEntry, (), StartDeviceWorker)
}  // namespace nfs::file

NFS_BIND_CODE(0x007ed55e, nfs::file::FileDeviceWorker::Run);
NFS_DIAGNOSTIC_CODE(0x007ed55e, nfs::file::FileDeviceWorker::Run);
NFS_BIND_CODE(0x007ed751, nfs::file::StartDeviceWorkerEntry);
NFS_DIAGNOSTIC_CODE(0x007ed751, nfs::file::StartDeviceWorkerEntry);
