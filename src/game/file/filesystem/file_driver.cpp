#include "game/file/filesystem/file_driver.h"
#include "game/file/original_data/objects.h"
#include "core/hook.h"

namespace nfs::file {
namespace {
template<class Fn> Fn* Slot(FileDriver* driver, unsigned offset) {
    return static_cast<Fn**>(driver->vtable)[offset / 4];
}

// The native dispatch reset is a single store, leaving the incoming EAX intact.
__attribute__((naked, noipa))
void NFS_THISCALL SetBaseDriverDispatch(FileDriver*) {
    asm volatile("movl $" NFS_ASM_AT(rdata_008A894C, , 0x008a894c) ", (%%ecx)\n\tret"
                 : : : "memory");
}

__attribute__((naked, noipa))
bool NFS_THISCALL InitializeDefaultDriver(FileDriver*) {
    // The default start slot acknowledges the request in AL only.
    asm volatile("movb $1, %%al\n\tret" ::: "eax");
}

void NFS_THISCALL RestoreUnchangedDriver(FileDriver*) {}

unsigned NFS_THISCALL RejectDriverWrite(FileDriver*, int, const void*, unsigned,
                                         void*, int) {
    return 0;
}

unsigned long long NFS_THISCALL UnknownDriverPosition(FileDriver*, int) {
    return 0;
}

unsigned long long NFS_THISCALL UnknownDriverCapacity(FileDriver*) {
    return 0;
}

__attribute__((naked, noipa))
unsigned NFS_THISCALL DefaultReadLimit(FileDriver*) {
    asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
}

}  // namespace
FileDriver* FileDriver::Construct(void* storage, const char* name) {
    auto* const driver = static_cast<FileDriver*>(storage);
    driver->ResetDispatch();
    char* out = reinterpret_cast<char*>(driver) + sizeof(FileDriver);
    while ((*out++ = *name++) != '\0') {}
    return driver;
}
FileDriver* FileDriver::ConstructWithDispatch(void* storage, const char* name,
                                              void* dispatch) {
    FileDriver* const driver = Construct(storage, name);
    driver->vtable = dispatch;
    return driver;
}
void FileDriver::ResetDispatch() { vtable = reinterpret_cast<void*>(NFS_AT_INT(rdata_008A894C)); }
const char* FileDriver::StoredName() const {
    return reinterpret_cast<const char*>(this) + sizeof(FileDriver);
}
const char* NFS_THISCALL FileDriver::StoredNameEntry(const FileDriver* self) {
    return self->StoredName();
}
const char* FileDriver::Name() {
    using Function = const char* NFS_THISCALL(void*);
    return Slot<Function>(this, 0x30)(this);
}
void FileDriver::Start() {
    using Function = void NFS_THISCALL(void*);
    Slot<Function>(this, 4)(this);
}
int FileDriver::Open(const char* path, unsigned mode, int* extra) {
    using Function = int NFS_THISCALL(void*, const char*, unsigned, int*);
    return Slot<Function>(this, 0xc)(this, path, mode, extra);
}
void FileDriver::Close(int handle) {
    using Function = void NFS_THISCALL(void*, int);
    Slot<Function>(this, 0x10)(this, handle);
}
unsigned FileDriver::Read(int handle, void* buffer, unsigned bytes, void* source, int sourceHandle) {
    using Function = unsigned NFS_THISCALL(void*, int, void*, unsigned, void*, int);
    return Slot<Function>(this, 0x14)(this, handle, buffer, bytes, source, sourceHandle);
}
unsigned FileDriver::Write(int handle, const void* buffer, unsigned bytes, void* source, int sourceHandle) {
    using Function = unsigned NFS_THISCALL(void*, int, const void*, unsigned, void*, int);
    return Slot<Function>(this, 0x18)(this, handle, buffer, bytes, source, sourceHandle);
}
unsigned long long FileDriver::Seek(int handle, unsigned low, unsigned high, int origin,
                                    void* source, int sourceHandle) {
    using Function = unsigned long long NFS_THISCALL(void*, int, unsigned, unsigned, int, void*, int);
    return Slot<Function>(this, 0x1c)(this, handle, low, high, origin, source, sourceHandle);
}
unsigned long long FileDriver::Size(int handle) {
    using Function = unsigned long long NFS_THISCALL(void*, int);
    return Slot<Function>(this, 0x20)(this, handle);
}
unsigned long long FileDriver::Position(int handle) {
    using Function = unsigned long long NFS_THISCALL(void*, int);
    return Slot<Function>(this, 0x24)(this, handle);
}
unsigned NFS_THISCALL FileDriver::RemoveReply(FileDriver*, const char*) {
    // The native caller loads the dispatch address into EAX before the call.
    asm volatile("movl (%%ecx), %%eax\n\tjmp *0x28(%%eax)" ::: "eax", "memory");
}
unsigned NFS_THISCALL FileDriver::DeclineRemove(FileDriver*, const char*) {
    // The default and archive drivers clear AL, leaving the upper bytes alone.
    asm volatile("xorb %%al, %%al\n\tret $4" ::: "eax", "cc");
}
unsigned long long FileDriver::AvailableBytes() {
    using Function = unsigned long long NFS_THISCALL(void*);
    return Slot<Function>(this, 0x2c)(this);
}
unsigned FileDriver::ReadLimit() {
    using Function = unsigned NFS_THISCALL(void*);
    return Slot<Function>(this, 0x34)(this);
}
}  // namespace nfs::file

NFS_BIND_CODE(0x0064af80, nfs::file::SetBaseDriverDispatch);
NFS_DIAGNOSTIC_CODE(0x0064af80, nfs::file::SetBaseDriverDispatch);
NFS_BIND_CODE(0x0064af90, nfs::file::InitializeDefaultDriver);
NFS_DIAGNOSTIC_CODE(0x0064af90, nfs::file::InitializeDefaultDriver);
NFS_BIND_CODE(0x0064afa0, nfs::file::RestoreUnchangedDriver);
NFS_DIAGNOSTIC_CODE(0x0064afa0, nfs::file::RestoreUnchangedDriver);
NFS_BIND_CODE(0x0064afb0, nfs::file::RejectDriverWrite);
NFS_DIAGNOSTIC_CODE(0x0064afb0, nfs::file::RejectDriverWrite);
NFS_BIND_CODE(0x0064afc0, nfs::file::UnknownDriverPosition);
NFS_DIAGNOSTIC_CODE(0x0064afc0, nfs::file::UnknownDriverPosition);
NFS_BIND_CODE(0x0064afe0, nfs::file::UnknownDriverCapacity);
NFS_DIAGNOSTIC_CODE(0x0064afe0, nfs::file::UnknownDriverCapacity);
NFS_BIND_CODE(0x0064b000, nfs::file::DefaultReadLimit);
NFS_DIAGNOSTIC_CODE(0x0064b000, nfs::file::DefaultReadLimit);
NFS_BIND_CODE(0x0064d1d0, nfs::file::UnknownDriverCapacity);
NFS_DIAGNOSTIC_CODE(0x0064d1d0, nfs::file::UnknownDriverCapacity);
NFS_BIND_CODE(0x0064d240, nfs::file::RestoreUnchangedDriver);
NFS_DIAGNOSTIC_CODE(0x0064d240, nfs::file::RestoreUnchangedDriver);
NFS_BIND_CODE(0x0064d350, nfs::file::RejectDriverWrite);
NFS_DIAGNOSTIC_CODE(0x0064d350, nfs::file::RejectDriverWrite);

NFS_BIND_CODE(0x0064aff0, nfs::file::FileDriver::StoredNameEntry);
NFS_DIAGNOSTIC_CODE(0x0064aff0, nfs::file::FileDriver::StoredNameEntry);
NFS_BIND_CODE(0x0064afd0, nfs::file::FileDriver::DeclineRemove);
NFS_DIAGNOSTIC_CODE(0x0064afd0, nfs::file::FileDriver::DeclineRemove);
NFS_BIND_CODE(0x0064d1c0, nfs::file::FileDriver::DeclineRemove);
NFS_DIAGNOSTIC_CODE(0x0064d1c0, nfs::file::FileDriver::DeclineRemove);
