#include "game/file/filesystem/device_files.h"
#include "core/hook.h"
#include "core/preserve.h"

namespace nfs::file {
namespace {
int OpenDeviceFile(void* device, const char* path, unsigned mode) {
    return DeviceFiles::Open(static_cast<FileDeviceWorker*>(device), path, mode);
}
void CloseDeviceFile(void* file) {
    DeviceFiles::Close(static_cast<FileHandleRecord*>(file));
}
}
NFS_TAKE_EAX_CDECL_R(2, int, Open_7edd78,
    ([[maybe_unused]] const char* path, [[maybe_unused]] unsigned mode), OpenDeviceFile)
NFS_TAKE_ESI_CDECL_R(0, void, Close_7ed545,
    ([[maybe_unused]] void* file), CloseDeviceFile)
void Report_7ed14a(void* file, unsigned* position, unsigned* extent) {
    DeviceFiles::Report(static_cast<FileHandleRecord*>(file), position, extent);
}
unsigned char Query_7ee073(const char* path, unsigned mode, unsigned* position, unsigned* extent) {
    return DeviceFiles::Query(path, mode, position, extent);
}
unsigned long long Query_7edd60(const void* path) {
    return DeviceFiles::AvailableBytes(static_cast<const char*>(path));
}
}
NFS_BIND_CODE(0x007edd78, nfs::file::Open_7edd78);
NFS_DIAGNOSTIC_CODE(0x007edd78, nfs::file::Open_7edd78);
NFS_BIND_CODE(0x007ed545, nfs::file::Close_7ed545);
NFS_DIAGNOSTIC_CODE(0x007ed545, nfs::file::Close_7ed545);
NFS_BIND_CODE(0x007ed14a, nfs::file::Report_7ed14a);
NFS_DIAGNOSTIC_CODE(0x007ed14a, nfs::file::Report_7ed14a);
NFS_BIND_CODE(0x007ee073, nfs::file::Query_7ee073);
NFS_DIAGNOSTIC_CODE(0x007ee073, nfs::file::Query_7ee073);
NFS_BIND_CODE(0x007edd60, nfs::file::Query_7edd60);
NFS_DIAGNOSTIC_CODE(0x007edd60, nfs::file::Query_7edd60);
