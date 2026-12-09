#include "game/file/filesystem/file_driver.h"
#include "core/original_data/shared/objects.h"
#include "game/memory/runtime_memory.h"
#include "core/fill.h"
#include "core/original.h"
#include "platform/files.h"
#include "platform/threads.h"

namespace nfs::file {
HostFileDriver* HostFileDriver::Construct(void* storage, const char* root) {
    FileDriver::Construct(storage, root);
    auto* const driver = static_cast<HostFileDriver*>(storage);
    driver->vtable = reinterpret_cast<void*>(NFS_AT_INT(rdata_008C2124, 0xc));
    return driver;
}
HostFileDriver* HostFileDriver::Destroy(unsigned flags) {
    ResetDispatch();
    if ((flags & 1) != 0) ::nfs::memory::runtime::Release(this);
    return this;
}
int HostFileDriver::Open(const char* path, unsigned mode) {
    unsigned share = 0;
    unsigned access = 0x80000000u;
    unsigned attributes = 0x80;
    if ((mode & 1) != 0) share = 1;
    else access = 0xc0000000u;
    const unsigned create = mode & 2;
    unsigned disposition = create != 0 ? ((~(mode >> 2)) & 1) | 2
                                       : ((mode & 4) != 0 ? 5 : 3);
    if ((mode & 8) != 0) attributes = 0x20000080u;
    if ((mode & 0x10) != 0) attributes |= 0x08000000u;
    const char* name = path;
    char buffer[0x104];
    if (path[0] == '/' || path[0] == '\\') {
        CopyText(buffer, Name());
        const unsigned length = TextLength(path) + 1;
        CopyBlock(buffer + TextLength(buffer), path, length);
        name = buffer;
    }
    const auto open = ::nfs::platform::files::CaptureOpen();
    int handle = reinterpret_cast<int>(open(name, access, share, nullptr,
                                            disposition, attributes, nullptr));
    if (handle != -1) return handle;
    if (create == 2 && (mode & 4) == 0) {
        disposition = (disposition & ~2u) | 1;
        handle = reinterpret_cast<int>(open(name, access, share, nullptr,
                                            disposition, attributes, nullptr));
        if (handle != -1) return handle;
    }
    return -1;
}
int HostFileDriver::Close(void* handle) { return ::nfs::platform::CloseHandle(handle); }
unsigned HostFileDriver::Read(void* handle, void* buffer, unsigned bytes) {
    unsigned read = bytes;
    ::nfs::platform::files::Read(handle, buffer, bytes, &read, nullptr);
    return read;
}
unsigned HostFileDriver::Write(void* handle, const void* buffer, unsigned bytes) {
    unsigned written = bytes;
    ::nfs::platform::files::Write(handle, buffer, bytes, &written, nullptr);
    return written;
}
unsigned long long HostFileDriver::Seek(void* handle, long distance, unsigned origin) {
    return ::nfs::platform::files::Seek(handle, distance, nullptr, origin == 1 ? 1 : 0);
}
unsigned long long HostFileDriver::Size(void* handle) {
    return ::nfs::platform::files::Size(handle, nullptr);
}
int HostFileDriver::Remove(const char* path) {
    return ::nfs::platform::files::Remove(path) == 1 ? 1 : 0;
}
unsigned long long HostFileDriver::AvailableBytes() const {
    unsigned long long available, total;
    if (::nfs::platform::files::FreeSpace(StoredName(), &available, &total, nullptr) == 0) return 0;
    return available;
}
int FileSearchRecord::Close() {
    if (reinterpret_cast<unsigned>(handle) == 0xffffffffu) return -1;
    return ::nfs::platform::files::CloseSearch(handle);
}
}  // namespace nfs::file
