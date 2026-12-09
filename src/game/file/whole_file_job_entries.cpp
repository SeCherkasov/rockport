#include "game/file/whole_file.h"
#include "game/file/filesystem/device_files.h"
#include "core/hook.h"

namespace nfs::file {
int Run_7edc56(FileDeviceWorker::Job* job, unsigned char* device, unsigned priority, void* request) {
    return reinterpret_cast<FileDeviceWorker*>(device)->Execute(job, priority, request);
}
int QueryFile_7f01b5(int priority, const char* const* path) {
    return WholeFile::Size(priority, *path);
}
template<unsigned Mode> int QueryViaDevice_7f01f3(const char* path) {
    return WholeFile::SizeOnDevice(path, Mode);
}
unsigned Query_7f0336(const char* path, unsigned* bytes, unsigned flags) {
    return reinterpret_cast<unsigned>(WholeFile::LoadOnDevice(path, bytes, flags, 1));
}
int Query_7f0378(const char* path, int* bytes, int flags) {
    return static_cast<int>(reinterpret_cast<unsigned>(WholeFile::LoadOnDevice(
        path, reinterpret_cast<unsigned*>(bytes), static_cast<unsigned>(flags), 0)));
}
int ReadSync_7f03b7(int priority, void** request) {
    return WholeFile::Read(priority, *reinterpret_cast<WholeFileTransfer*>(request));
}
int Run_7f0403(const char* path, unsigned destination, unsigned bytes, unsigned flags) {
    return WholeFile::ReadOnDevice(path, reinterpret_cast<void*>(destination), bytes, flags, 1);
}
int Run_7f0445(const char* path, unsigned destination, unsigned bytes, unsigned flags) {
    return WholeFile::ReadOnDevice(path, reinterpret_cast<void*>(destination), bytes, flags, 0);
}
int QueryAll_7f0484(void*, void* request) {
    return WholeFile::LoadMany(*static_cast<WholeFileBatch*>(request));
}
bool Run_7f04e2(int count, const char* const* paths, unsigned results, unsigned bytes, unsigned flags) {
    return WholeFile::LoadManyOnDevice(count, paths, reinterpret_cast<int*>(results),
        reinterpret_cast<int*>(bytes), flags, 1);
}
bool QueryNames_7f0538(int count, const char** paths, int* results, int* bytes, int flags) {
    return WholeFile::LoadManyOnDevice(count, paths, results, bytes, static_cast<unsigned>(flags), 0);
}
int ReadViaDevice_7f0701(const char* path, void* flags) {
    return static_cast<int>(reinterpret_cast<unsigned>(WholeFile::LoadArchiveOnDevice(
        path, reinterpret_cast<unsigned>(flags), 1)));
}
int RunFileRequest_7f0737(const char* path, unsigned flags) {
    return static_cast<int>(reinterpret_cast<unsigned>(WholeFile::LoadArchiveOnDevice(path, flags, 0)));
}
int WriteFile_7f076a(int priority, const unsigned* request) {
    return WholeFile::Write(priority, *reinterpret_cast<const WholeFileTransfer*>(request));
}
int WriteVia_7f07fb(const char* path, unsigned buffer, unsigned bytes) {
    return WholeFile::WriteOnDevice(path, reinterpret_cast<void*>(buffer), bytes, 0);
}
}
namespace nfs::sweep53 {
void* Device_7edca5(const char* path) { return file::DeviceFiles::DeviceForPath(path); }
int WriteThroughCache_7f07b9(const char* path, void* buffer, unsigned bytes) {
    return file::WholeFile::WriteOnDevice(path, buffer, bytes, 1);
}
}

NFS_BIND_CODE(0x007edc56, nfs::file::Run_7edc56);
NFS_DIAGNOSTIC_CODE(0x007edc56, nfs::file::Run_7edc56);
NFS_BIND_CODE(0x007f01f3, nfs::file::QueryViaDevice_7f01f3<1u>);
NFS_DIAGNOSTIC_CODE(0x007f01f3, nfs::file::QueryViaDevice_7f01f3<1u>);
NFS_BIND_CODE(0x007f0223, nfs::file::QueryViaDevice_7f01f3<0u>);
NFS_DIAGNOSTIC_CODE(0x007f0223, nfs::file::QueryViaDevice_7f01f3<0u>);
NFS_BIND_CODE(0x007f01b5, nfs::file::QueryFile_7f01b5);
NFS_DIAGNOSTIC_CODE(0x007f01b5, nfs::file::QueryFile_7f01b5);
NFS_BIND_CODE(0x007f03b7, nfs::file::ReadSync_7f03b7);
NFS_DIAGNOSTIC_CODE(0x007f03b7, nfs::file::ReadSync_7f03b7);
NFS_BIND_CODE(0x007f0484, nfs::file::QueryAll_7f0484);
NFS_DIAGNOSTIC_CODE(0x007f0484, nfs::file::QueryAll_7f0484);
NFS_BIND_CODE(0x007f0336, nfs::file::Query_7f0336);
NFS_DIAGNOSTIC_CODE(0x007f0336, nfs::file::Query_7f0336);
NFS_BIND_CODE(0x007f0378, nfs::file::Query_7f0378);
NFS_DIAGNOSTIC_CODE(0x007f0378, nfs::file::Query_7f0378);
NFS_BIND_CODE(0x007f0403, nfs::file::Run_7f0403);
NFS_DIAGNOSTIC_CODE(0x007f0403, nfs::file::Run_7f0403);
NFS_BIND_CODE(0x007f0445, nfs::file::Run_7f0445);
NFS_DIAGNOSTIC_CODE(0x007f0445, nfs::file::Run_7f0445);
NFS_BIND_CODE(0x007f0538, nfs::file::QueryNames_7f0538);
NFS_DIAGNOSTIC_CODE(0x007f0538, nfs::file::QueryNames_7f0538);
NFS_BIND_CODE(0x007f0701, nfs::file::ReadViaDevice_7f0701);
NFS_DIAGNOSTIC_CODE(0x007f0701, nfs::file::ReadViaDevice_7f0701);
NFS_BIND_CODE(0x007f0737, nfs::file::RunFileRequest_7f0737);
NFS_DIAGNOSTIC_CODE(0x007f0737, nfs::file::RunFileRequest_7f0737);
NFS_BIND_CODE(0x007f07fb, nfs::file::WriteVia_7f07fb);
NFS_DIAGNOSTIC_CODE(0x007f07fb, nfs::file::WriteVia_7f07fb);
NFS_BIND_CODE(0x007f076a, nfs::file::WriteFile_7f076a);
NFS_DIAGNOSTIC_CODE(0x007f076a, nfs::file::WriteFile_7f076a);
NFS_BIND_CODE(0x007edca5, nfs::sweep53::Device_7edca5);
NFS_DIAGNOSTIC_CODE(0x007edca5, nfs::sweep53::Device_7edca5);
NFS_BIND_CODE(0x007f07b9, nfs::sweep53::WriteThroughCache_7f07b9);
NFS_DIAGNOSTIC_CODE(0x007f07b9, nfs::sweep53::WriteThroughCache_7f07b9);
NFS_BIND_CODE(0x007f04e2, nfs::file::Run_7f04e2);
NFS_DIAGNOSTIC_CODE(0x007f04e2, nfs::file::Run_7f04e2);
