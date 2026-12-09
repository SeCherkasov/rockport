#include "game/file/filesystem/file_driver.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "core/original_data/shared/objects.h"
#include "game/file/original_data/objects.h"

namespace nfs::file {
namespace {
// The base and streaming-device tables share the base dispatch reset but
// access the original deleting flag through different native frames.
__attribute__((naked, noipa))
FileDriver* NFS_THISCALL DeleteBaseDriver(FileDriver*, unsigned) {
    NFS_DELETE_AFTER_BASE_DISPATCH(NFS_AT(rdata_008A894C), &memory::runtime::ReleaseUnspecified);
}

__attribute__((naked, noipa))
FileDriver* NFS_THISCALL DeleteStreamingDriver(FileDriver*, unsigned) {
    NFS_DELETE_AFTER_FRAMED_BASE_DISPATCH(NFS_AT(rdata_008A894C), &memory::runtime::ReleaseUnspecified);
}
}  // namespace

FileDriver* NFS_THISCALL FileDriver::ConstructNative(void* storage, const char* name) {
    return Construct(storage, name);
}
FileDriver* NFS_THISCALL FileDriver::ConstructDeviceNative(
    void* storage, const char* name) {
    return ConstructWithDispatch(storage, name,
        reinterpret_cast<void*>(NFS_AT(rdata_008C1FB4)));
}
void* NFS_THISCALL Construct_7eff2f(void* self, const char* name) {
    return HostFileDriver::Construct(self, name);
}
void* NFS_THISCALL Destroy_7eff51(void* self, unsigned flags) {
    return static_cast<HostFileDriver*>(self)->Destroy(flags);
}
int NFS_THISCALL Open_7eff71(void* self, const char* path, unsigned mode, int*) {
    return static_cast<HostFileDriver*>(self)->Open(path, mode);
}
int NFS_THISCALL Close_7f0084(void*, void* handle) { return HostFileDriver::Close(handle); }
unsigned NFS_THISCALL Read_7f008e(void*, void* handle, void* buffer, unsigned bytes, unsigned, unsigned) {
    return HostFileDriver::Read(handle, buffer, bytes);
}
unsigned NFS_THISCALL Write_7f00ad(void*, void* handle, const void* buffer, unsigned bytes, unsigned, unsigned) {
    return HostFileDriver::Write(handle, buffer, bytes);
}
unsigned long long NFS_STDCALL Seek_7f00cc(void* handle, long distance, unsigned, unsigned origin, unsigned, unsigned) {
    return HostFileDriver::Seek(handle, distance, origin);
}
unsigned long long NFS_THISCALL Size_7f00f7(void*, void* handle) { return HostFileDriver::Size(handle); }
int NFS_THISCALL Delete_7f010b(void*, const char* path) { return HostFileDriver::Remove(path); }
unsigned long long NFS_THISCALL FreeBytes_7f0121(void* self) {
    return static_cast<HostFileDriver*>(self)->AvailableBytes();
}
int CloseSearch_7f08e8(void* record) { return static_cast<FileSearchRecord*>(record)->Close(); }
}  // namespace nfs::file

NFS_BIND_CODE(0x00659270, nfs::file::DeleteBaseDriver);
NFS_DIAGNOSTIC_CODE(0x00659270, nfs::file::DeleteBaseDriver);
NFS_BIND_CODE(0x007ee645, nfs::file::DeleteStreamingDriver);
NFS_DIAGNOSTIC_CODE(0x007ee645, nfs::file::DeleteStreamingDriver);

NFS_BIND_CODE(0x007ecfec, nfs::file::FileDriver::ConstructNative);
NFS_DIAGNOSTIC_CODE(0x007ecfec, nfs::file::FileDriver::ConstructNative);
NFS_BIND_CODE(0x007ee2c9, nfs::file::FileDriver::ConstructDeviceNative);
NFS_DIAGNOSTIC_CODE(0x007ee2c9, nfs::file::FileDriver::ConstructDeviceNative);
NFS_BIND_CODE(0x007eff2f, nfs::file::Construct_7eff2f);
NFS_DIAGNOSTIC_CODE(0x007eff2f, nfs::file::Construct_7eff2f);
NFS_BIND_CODE(0x007eff51, nfs::file::Destroy_7eff51);
NFS_DIAGNOSTIC_CODE(0x007eff51, nfs::file::Destroy_7eff51);
NFS_BIND_CODE(0x007eff71, nfs::file::Open_7eff71);
NFS_DIAGNOSTIC_CODE(0x007eff71, nfs::file::Open_7eff71);
NFS_BIND_CODE(0x007f0084, nfs::file::Close_7f0084);
NFS_DIAGNOSTIC_CODE(0x007f0084, nfs::file::Close_7f0084);
NFS_BIND_CODE(0x007f008e, nfs::file::Read_7f008e);
NFS_DIAGNOSTIC_CODE(0x007f008e, nfs::file::Read_7f008e);
NFS_BIND_CODE(0x007f00ad, nfs::file::Write_7f00ad);
NFS_DIAGNOSTIC_CODE(0x007f00ad, nfs::file::Write_7f00ad);
NFS_BIND_CODE(0x007f00cc, nfs::file::Seek_7f00cc);
NFS_DIAGNOSTIC_CODE(0x007f00cc, nfs::file::Seek_7f00cc);
NFS_BIND_CODE(0x007f00f7, nfs::file::Size_7f00f7);
NFS_DIAGNOSTIC_CODE(0x007f00f7, nfs::file::Size_7f00f7);
NFS_BIND_CODE(0x007f010b, nfs::file::Delete_7f010b);
NFS_DIAGNOSTIC_CODE(0x007f010b, nfs::file::Delete_7f010b);
NFS_BIND_CODE(0x007f0121, nfs::file::FreeBytes_7f0121);
NFS_DIAGNOSTIC_CODE(0x007f0121, nfs::file::FreeBytes_7f0121);
NFS_BIND_CODE(0x007f08e8, nfs::file::CloseSearch_7f08e8);
NFS_DIAGNOSTIC_CODE(0x007f08e8, nfs::file::CloseSearch_7f08e8);
