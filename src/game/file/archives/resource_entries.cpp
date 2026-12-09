#include "game/file/archives/resource_file.h"
#include "core/hook.h"
#include "core/original.h"
namespace nfs::file {
void NFS_THISCALL Finish_658f40(void* self) {
    static_cast<ResourceFile*>(self)->FinishLoading();
}
void NFS_THISCALL Release_658ee0(void* self) {
    static_cast<ResourceFile*>(self)->Destroy();
}
void* NFS_THISCALL Construct_65fca0(void* self, const char* name, unsigned kind,
                                   unsigned flags, unsigned offset, unsigned size) {
    return ResourceFile::Construct(self, name, kind, flags, offset, size);
}
void NFS_THISCALL SwapName_64a480(void* self, void* name) {
    static_cast<ResourceFile*>(self)->SetName(static_cast<const char*>(name));
}
void NFS_THISCALL StoreTwo_64abe0(void* self, unsigned flags, void* name) {
    static_cast<ResourceFile*>(self)->SetAllocation(flags, static_cast<const char*>(name));
}
void NFS_THISCALL ResourceFile_AllocateMemory(void* self, unsigned char forced) {
    static_cast<ResourceFile*>(self)->AllocateMemory(forced);
}
void NFS_THISCALL ResourceFile_FreeMemory(void* self) {
    static_cast<ResourceFile*>(self)->FreeMemory();
}
void NFS_THISCALL LoadData_658ec0(void* self, void* data) {
    static_cast<ResourceFile*>(self)->LoadData(data);
}
void NFS_THISCALL UnloadData_658ea0(void* self) {
    static_cast<ResourceFile*>(self)->UnloadData();
}
unsigned NFS_THISCALL BeginLoad_6616f0(void* self, unsigned callback, unsigned context) {
    return static_cast<ResourceFile*>(self)->BeginLoad(
        reinterpret_cast<ResourceFile::Completion*>(callback), context);
}
}
NFS_BIND_CODE(0x658ee0, nfs::file::Release_658ee0);
NFS_DIAGNOSTIC_CODE(0x658ee0, nfs::file::Release_658ee0);
NFS_BIND_CODE(0x65fca0, nfs::file::Construct_65fca0);
NFS_DIAGNOSTIC_CODE(0x65fca0, nfs::file::Construct_65fca0);
NFS_BIND_CODE(0x64a480, nfs::file::SwapName_64a480);
NFS_DIAGNOSTIC_CODE(0x64a480, nfs::file::SwapName_64a480);
NFS_BIND_CODE(0x64abe0, nfs::file::StoreTwo_64abe0);
NFS_DIAGNOSTIC_CODE(0x64abe0, nfs::file::StoreTwo_64abe0);
NFS_BIND_CODE(0x64ac00, nfs::file::ResourceFile_AllocateMemory);
NFS_DIAGNOSTIC_CODE(0x64ac00, nfs::file::ResourceFile_AllocateMemory);
NFS_BIND_CODE(0x64ac80, nfs::file::ResourceFile_FreeMemory);
NFS_DIAGNOSTIC_CODE(0x64ac80, nfs::file::ResourceFile_FreeMemory);
NFS_BIND_CODE(0x658ec0, nfs::file::LoadData_658ec0);
NFS_DIAGNOSTIC_CODE(0x658ec0, nfs::file::LoadData_658ec0);
NFS_BIND_CODE(0x658ea0, nfs::file::UnloadData_658ea0);
NFS_DIAGNOSTIC_CODE(0x658ea0, nfs::file::UnloadData_658ea0);
NFS_BIND_CODE(0x6616f0, nfs::file::BeginLoad_6616f0);
NFS_DIAGNOSTIC_CODE(0x6616f0, nfs::file::BeginLoad_6616f0);

NFS_BIND_CODE(0x00658f40, nfs::file::Finish_658f40);
NFS_DIAGNOSTIC_CODE(0x00658f40, nfs::file::Finish_658f40);
