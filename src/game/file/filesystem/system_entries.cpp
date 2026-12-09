#include "game/memory/runtime_memory.h"
#include "game/file/filesystem/system.h"
#include "core/hook.h"

namespace nfs::file {
void* RecordFor_7ed010(unsigned handle) {
    return FileSystem::DeviceForHandle(handle);
}
int NFS_STDCALL MakeRequestHandle(unsigned device) {
    return static_cast<int>(FileSystem::NewOperationHandle(
        reinterpret_cast<FileDeviceWorker*>(device)));
}
unsigned ArenaSize() { return FileSystem::RequiredArenaBytes(); }
int PostRecord(unsigned driver) { return FileSystem::MountDevice(driver); }
void* TakeRecord_7ed475() { return FileSystem::AcquireOperation(); }
void* TakeFreeRecord_7ed4db() { return FileSystem::AcquireHandle(); }
void ReleaseRecord_7ed50c(void* record) {
    FileSystem::ReleaseHandle(static_cast<FileHandleRecord*>(record));
}
void NFS_THISCALL Complete_7ed4a1(void* self, void* owner) {
    static_cast<FileOperation*>(self)->Cancel(static_cast<FileDeviceWorker*>(owner));
}
unsigned char Init_7ee0ca(void* storage, unsigned bytes) {
    return FileSystem::Start(storage, bytes);
}
void Shutdown_7eded4() { FileSystem::Shutdown(); }
}  // namespace nfs::file
namespace nfs::sweep53 {
void CloseRecord_7ed66a(int index) { ::nfs::file::FileSystem::CloseDevice(index); }
}
namespace nfs::stl {
void* NFS_THISCALL Construct_7ee665(void* self) {
    return ::nfs::file::FileSystem::Construct(self);
}
void NFS_THISCALL Destruct_7ee6ad(void* self) {
    static_cast<::nfs::file::FileSystem*>(self)->ClearQueues();
}
}
namespace nfs::file {
namespace {
void* NFS_THISCALL DestroySystem(void* self, unsigned flags) {
    static_cast<FileSystem*>(self)->ClearQueues();
    if ((flags & 1u) != 0) ::nfs::memory::runtime::Release(self);
    return self;
}
}
}
NFS_BIND_CODE(0x007ed010, nfs::file::RecordFor_7ed010);
NFS_DIAGNOSTIC_CODE(0x007ed010, nfs::file::RecordFor_7ed010);
NFS_BIND_CODE(0x007ed02f, nfs::file::MakeRequestHandle);
NFS_DIAGNOSTIC_CODE(0x007ed02f, nfs::file::MakeRequestHandle);
NFS_BIND_CODE(0x007ed118, nfs::file::ArenaSize);
NFS_DIAGNOSTIC_CODE(0x007ed118, nfs::file::ArenaSize);
NFS_BIND_CODE(0x007ed62f, nfs::file::PostRecord);
NFS_DIAGNOSTIC_CODE(0x007ed62f, nfs::file::PostRecord);
NFS_BIND_CODE(0x007ed475, nfs::file::TakeRecord_7ed475);
NFS_DIAGNOSTIC_CODE(0x007ed475, nfs::file::TakeRecord_7ed475);
NFS_BIND_CODE(0x007ed4db, nfs::file::TakeFreeRecord_7ed4db);
NFS_DIAGNOSTIC_CODE(0x007ed4db, nfs::file::TakeFreeRecord_7ed4db);
NFS_BIND_CODE(0x007ed4a1, nfs::file::Complete_7ed4a1);
NFS_DIAGNOSTIC_CODE(0x007ed4a1, nfs::file::Complete_7ed4a1);
NFS_BIND_CODE(0x007ed50c, nfs::file::ReleaseRecord_7ed50c);
NFS_DIAGNOSTIC_CODE(0x007ed50c, nfs::file::ReleaseRecord_7ed50c);
NFS_BIND_CODE(0x007ee0ca, nfs::file::Init_7ee0ca);
NFS_DIAGNOSTIC_CODE(0x007ee0ca, nfs::file::Init_7ee0ca);
NFS_BIND_CODE(0x007eded4, nfs::file::Shutdown_7eded4);
NFS_DIAGNOSTIC_CODE(0x007eded4, nfs::file::Shutdown_7eded4);
NFS_BIND_CODE(0x007ed66a, nfs::sweep53::CloseRecord_7ed66a);
NFS_DIAGNOSTIC_CODE(0x007ed66a, nfs::sweep53::CloseRecord_7ed66a);
NFS_BIND_CODE(0x007ee665, nfs::stl::Construct_7ee665);
NFS_DIAGNOSTIC_CODE(0x007ee665, nfs::stl::Construct_7ee665);
NFS_BIND_CODE(0x007ee6ad, nfs::stl::Destruct_7ee6ad);
NFS_DIAGNOSTIC_CODE(0x007ee6ad, nfs::stl::Destruct_7ee6ad);
NFS_BIND_CODE(0x007ee6ec, nfs::file::DestroySystem);
NFS_DIAGNOSTIC_CODE(0x007ee6ec, nfs::file::DestroySystem);
