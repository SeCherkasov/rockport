#include "game/file/filesystem/disculatordriver.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"

namespace nfs::file {
namespace {
__attribute__((noipa, force_align_arg_pointer))
DisculatorDriver* DeleteDriver(DisculatorDriver* driver, const volatile unsigned char* flags) {
    // 0x65AC70 restores the base dispatch before reading the caller's flag.
    driver->driver.ResetDispatch();
    if ((*flags & 1u) != 0u) memory::runtime::Release(driver);
    return driver;
}

__attribute__((naked, noipa))
DisculatorDriver* NFS_THISCALL DeleteDriverEntry(DisculatorDriver*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : [body] "i"(&DeleteDriver) : "memory");
}
}  // namespace

void* DisculatorDriver_Create(const char* table, const char* stem) {
    return DisculatorDriver::Create(table, stem);
}
void PostClose_64d070(void* file) { DisculatorDriver::PostClose(static_cast<FileHandleRecord*>(file)); }
void* NFS_THISCALL Construct_64d110(void* self, void* source, void* name) {
    return DisculatorFile::Construct(self, *static_cast<DisculatorEntry*>(source), static_cast<const char*>(name));
}
void NFS_THISCALL ReleaseName_64d160(DisculatorFile* self) {
    self->ReleaseName();
}
void* NFS_THISCALL Construct_64d1a0(void* self) { return DisculatorDriver::Construct(self); }
bool NFS_THISCALL DisculatorDriverInit(void* self) { return static_cast<DisculatorDriver*>(self)->Initialize(); }
void* NFS_THISCALL Destroy_64d250(void* self, unsigned char flags) {
    return static_cast<DisculatorFile*>(self)->Destroy(flags);
}
void* NFS_THISCALL FindNearest_64d3b0(void* self, unsigned path) {
    return static_cast<DisculatorDriver*>(self)->FindNearest(reinterpret_cast<const char*>(path));
}
void* NFS_THISCALL Locate_64d490(void* self, unsigned* size, unsigned path) {
    return static_cast<DisculatorDriver*>(self)->Locate(size, reinterpret_cast<const char*>(path));
}
void* LocateGlobal_64d4f0(unsigned* size, unsigned path) {
    auto* const driver = DisculatorDriver::Current();
    if (driver != nullptr) return driver->Locate(size, reinterpret_cast<const char*>(path));
    *size = 0;
    return reinterpret_cast<void*>(path);
}
int NFS_THISCALL Field10_64d4d0(void* self, unsigned path) {
    return static_cast<DisculatorDriver*>(self)->FileSize(reinterpret_cast<const char*>(path));
}
int NFS_THISCALL Open_65aca0(void* self, const char* name, int, int* handle) {
    return static_cast<DisculatorDriver*>(self)->Open(name, handle);
}
void NFS_THISCALL Close_65ad50(void*, void* file) {
    DisculatorDriver::Close(static_cast<DisculatorFile*>(file));
}
bool NFS_THISCALL LoadGiantFiles_6610b0(void* self, const char* table, const char* stem) {
    return DisculatorDriver::LoadGiantFiles(static_cast<DisculatorDriver*>(self), table, stem);
}
void* NFS_THISCALL Slot_64d1e0(void* self, unsigned index) {
    return static_cast<DisculatorDriver*>(self)->ArchiveName(index);
}
unsigned long long NFS_STDCALL DisculatorDriver_Seek(void* self, unsigned low,
    unsigned high, unsigned, unsigned, unsigned) {
    return static_cast<DisculatorFile*>(self)->Seek((static_cast<unsigned long long>(high) << 32) | low);
}
unsigned long long NFS_STDCALL DisculatorFileSize(void* self) { return static_cast<DisculatorFile*>(self)->length; }
unsigned long long NFS_STDCALL DisculatorFilePosition(void* self) { return static_cast<DisculatorFile*>(self)->position; }
}  // namespace nfs::file
namespace nfs::sweep23 {
int NFS_THISCALL DisculatorDriver_Read(void* self, void* file, unsigned destination,
    unsigned length, void* device, void* handle) {
    return static_cast<::nfs::file::DisculatorDriver*>(self)->Read(static_cast<file::DisculatorFile*>(file),
        reinterpret_cast<void*>(destination), length, static_cast<file::FileDriver*>(device), reinterpret_cast<int>(handle));
}
}

NFS_BIND_CODE(0x00661cc0, nfs::file::DisculatorDriver_Create);
NFS_DIAGNOSTIC_CODE(0x00661cc0, nfs::file::DisculatorDriver_Create);

NFS_BIND_CODE(0x0064d060, nfs::file::DisculatorDriver::CompleteClose);
NFS_DIAGNOSTIC_CODE(0x0064d060, nfs::file::DisculatorDriver::CompleteClose);

NFS_BIND_CODE(0x0064d070, nfs::file::PostClose_64d070);
NFS_DIAGNOSTIC_CODE(0x0064d070, nfs::file::PostClose_64d070);

NFS_BIND_CODE(0x0064d110, nfs::file::Construct_64d110);
NFS_DIAGNOSTIC_CODE(0x0064d110, nfs::file::Construct_64d110);

NFS_BIND_CODE(0x0064d160, nfs::file::ReleaseName_64d160);
NFS_DIAGNOSTIC_CODE(0x0064d160, nfs::file::ReleaseName_64d160);

NFS_BIND_CODE(0x0064d1a0, nfs::file::Construct_64d1a0);
NFS_DIAGNOSTIC_CODE(0x0064d1a0, nfs::file::Construct_64d1a0);

NFS_BIND_CODE(0x0064d200, nfs::file::DisculatorDriverInit);
NFS_DIAGNOSTIC_CODE(0x0064d200, nfs::file::DisculatorDriverInit);

NFS_BIND_CODE(0x0064d250, nfs::file::Destroy_64d250);
NFS_DIAGNOSTIC_CODE(0x0064d250, nfs::file::Destroy_64d250);

NFS_BIND_CODE(0x0064d3b0, nfs::file::FindNearest_64d3b0);
NFS_DIAGNOSTIC_CODE(0x0064d3b0, nfs::file::FindNearest_64d3b0);

NFS_BIND_CODE(0x0064d490, nfs::file::Locate_64d490);
NFS_DIAGNOSTIC_CODE(0x0064d490, nfs::file::Locate_64d490);

NFS_BIND_CODE(0x0064d4d0, nfs::file::Field10_64d4d0);
NFS_DIAGNOSTIC_CODE(0x0064d4d0, nfs::file::Field10_64d4d0);

NFS_BIND_CODE(0x0064d4f0, nfs::file::LocateGlobal_64d4f0);
NFS_DIAGNOSTIC_CODE(0x0064d4f0, nfs::file::LocateGlobal_64d4f0);

NFS_BIND_CODE(0x0065aca0, nfs::file::Open_65aca0);
NFS_DIAGNOSTIC_CODE(0x0065aca0, nfs::file::Open_65aca0);

NFS_BIND_CODE(0x0065ac70, nfs::file::DeleteDriverEntry);
NFS_DIAGNOSTIC_CODE(0x0065ac70, nfs::file::DeleteDriverEntry);

NFS_BIND_CODE(0x0065ad50, nfs::file::Close_65ad50);
NFS_DIAGNOSTIC_CODE(0x0065ad50, nfs::file::Close_65ad50);

NFS_BIND_CODE(0x006610b0, nfs::file::LoadGiantFiles_6610b0);
NFS_DIAGNOSTIC_CODE(0x006610b0, nfs::file::LoadGiantFiles_6610b0);

NFS_BIND_CODE(0x0064d1e0, nfs::file::Slot_64d1e0);
NFS_DIAGNOSTIC_CODE(0x0064d1e0, nfs::file::Slot_64d1e0);

NFS_BIND_CODE(0x0064d360, nfs::file::DisculatorDriver_Seek);
NFS_DIAGNOSTIC_CODE(0x0064d360, nfs::file::DisculatorDriver_Seek);

NFS_BIND_CODE(0x0064d390, nfs::file::DisculatorFileSize);
NFS_DIAGNOSTIC_CODE(0x0064d390, nfs::file::DisculatorFileSize);

NFS_BIND_CODE(0x0064d3a0, nfs::file::DisculatorFilePosition);
NFS_DIAGNOSTIC_CODE(0x0064d3a0, nfs::file::DisculatorFilePosition);

NFS_BIND_CODE(0x0064d280, nfs::sweep23::DisculatorDriver_Read);
NFS_DIAGNOSTIC_CODE(0x0064d280, nfs::sweep23::DisculatorDriver_Read);
