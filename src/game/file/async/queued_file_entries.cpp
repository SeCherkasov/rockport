#include "game/file/async/queuedfile.h"
#include "game/file/async/queuedfilebundle.h"
#include "game/file/async/queued_file_service.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::file {
void* NFS_THISCALL QueuedFile_6609f0(void* self, unsigned destination, const char* name,
    unsigned offset, unsigned length, unsigned done, unsigned context, const unsigned* options) {
    return QueuedFile::Construct(self, reinterpret_cast<void*>(destination), name,
        static_cast<int>(offset), static_cast<int>(length), done,
        reinterpret_cast<void*>(context), reinterpret_cast<const QueuedFileOptions*>(options));
}
void NFS_THISCALL CallDoneCallback_65a940(void* self, int cancelled) {
    static_cast<QueuedFile*>(self)->CallDoneCallback(cancelled);
}
void NFS_THISCALL DestroyQueuedFile_65a9c0(void* self) {
    static_cast<QueuedFile*>(self)->Destroy();
}
void NFS_THISCALL Enqueue_64cd50(void* self) { QueuedFile::ReadDone(self); }
void NFS_THISCALL QueuedFile_BeginRead(void* self) { static_cast<QueuedFile*>(self)->BeginRead(); }
void NFS_THISCALL SetValue_64ccb0(void* self, unsigned value) { static_cast<QueuedFile*>(self)->SetExtra(value); }
int IsQueuedFileBusy() { return QueuedFileService::IsBusy(); }
void CheckQueuedFileCallbacks() { QueuedFileService::CheckCallbacks(); }
void StartQueuedLoads_661aa0() { QueuedFileService::StartLoads(); }
void BlockWhileQueuedFileBusy_661c80() { QueuedFileService::BlockWhileBusy(); }
void NFS_THISCALL BeginRead_661a30(void* self) { static_cast<QueuedFileBundle*>(self)->BeginRead(); }
bool NFS_THISCALL QueuedFileBundle_TestAddQueuedFile(void* self, void* request) {
    return static_cast<QueuedFileBundle*>(self)->TryAdd(static_cast<QueuedFile*>(request));
}
void NFS_THISCALL Deliver_65d630(void* self, int status) { static_cast<QueuedFileBundle*>(self)->Deliver(status); }
unsigned QueueFile_660ee0(unsigned destination, const char* name, unsigned offset,
    unsigned bytes, unsigned done, unsigned context, unsigned options) {
    return QueuedFileService::QueueCompatibility(reinterpret_cast<void*>(destination), name, offset,
        bytes, done, reinterpret_cast<void*>(context), reinterpret_cast<const QueuedFileOptions*>(options));
}
void* Queue_661010(unsigned destination, unsigned name, unsigned offset, unsigned bytes,
    unsigned done, unsigned context, unsigned extra, unsigned options) {
    return QueuedFileService::QueueWithExtra(reinterpret_cast<void*>(destination),
        reinterpret_cast<const char*>(name), offset, bytes, done,
        reinterpret_cast<void*>(context), extra, reinterpret_cast<const QueuedFileOptions*>(options));
}
}  // namespace nfs::file

NFS_BIND_CODE(0x006609f0, nfs::file::QueuedFile_6609f0);
NFS_DIAGNOSTIC_CODE(0x006609f0, nfs::file::QueuedFile_6609f0);
NFS_BIND_CODE(0x0065a940, nfs::file::CallDoneCallback_65a940);
NFS_DIAGNOSTIC_CODE(0x0065a940, nfs::file::CallDoneCallback_65a940);
NFS_BIND_CODE(0x0065a9c0, nfs::file::DestroyQueuedFile_65a9c0);
NFS_DIAGNOSTIC_CODE(0x0065a9c0, nfs::file::DestroyQueuedFile_65a9c0);
NFS_BIND_CODE(0x0064cd50, nfs::file::Enqueue_64cd50);
NFS_DIAGNOSTIC_CODE(0x0064cd50, nfs::file::Enqueue_64cd50);
NFS_BIND_CODE(0x0064ccb0, nfs::file::SetValue_64ccb0);
NFS_DIAGNOSTIC_CODE(0x0064ccb0, nfs::file::SetValue_64ccb0);
NFS_BIND_CODE(0x0064ce40, nfs::file::IsQueuedFileBusy);
NFS_DIAGNOSTIC_CODE(0x0064ce40, nfs::file::IsQueuedFileBusy);
NFS_BIND_CODE(0x00660b40, nfs::file::QueuedFile_BeginRead);
NFS_DIAGNOSTIC_CODE(0x00660b40, nfs::file::QueuedFile_BeginRead);
NFS_BIND_CODE(0x00660d90, nfs::file::CheckQueuedFileCallbacks);
NFS_DIAGNOSTIC_CODE(0x00660d90, nfs::file::CheckQueuedFileCallbacks);
NFS_BIND_CODE(0x00661aa0, nfs::file::StartQueuedLoads_661aa0);
NFS_DIAGNOSTIC_CODE(0x00661aa0, nfs::file::StartQueuedLoads_661aa0);
NFS_BIND_CODE(0x00661c80, nfs::file::BlockWhileQueuedFileBusy_661c80);
NFS_DIAGNOSTIC_CODE(0x00661c80, nfs::file::BlockWhileQueuedFileBusy_661c80);
NFS_BIND_CODE(0x00661a30, nfs::file::BeginRead_661a30);
NFS_DIAGNOSTIC_CODE(0x00661a30, nfs::file::BeginRead_661a30);
NFS_BIND_CODE(0x00660c10, nfs::file::QueuedFileBundle_TestAddQueuedFile);
NFS_DIAGNOSTIC_CODE(0x00660c10, nfs::file::QueuedFileBundle_TestAddQueuedFile);
NFS_BIND_CODE(0x0065d630, nfs::file::Deliver_65d630);
NFS_DIAGNOSTIC_CODE(0x0065d630, nfs::file::Deliver_65d630);
NFS_BIND_CODE(0x00660ee0, nfs::file::QueueFile_660ee0);
NFS_DIAGNOSTIC_CODE(0x00660ee0, nfs::file::QueueFile_660ee0);
NFS_BIND_CODE(0x00661010, nfs::file::Queue_661010);
NFS_DIAGNOSTIC_CODE(0x00661010, nfs::file::Queue_661010);
