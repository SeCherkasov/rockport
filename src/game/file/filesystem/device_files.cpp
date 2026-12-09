#include "game/file/filesystem/platform_settings.h"
#include "game/memory/pools/platform_block_transfers.h"
#include "core/original_data/shared/objects.h"
#include "game/file/original_data/objects.h"
#include "game/string/byte_string.h"
#include "game/string/locale/text.h"
#include "game/file/filesystem/device_files.h"
#include "game/file/filesystem/file_driver.h"
#include "core/opaque.h"
#include "core/fill.h"

namespace nfs::sweep15 {
}
namespace nfs::file {
namespace {
const char* DevicePathSeparator() {
    static constexpr char separator[] = "/";
    return separator;
}
}  // namespace
FileDeviceWorker* DeviceFiles::DeviceForPath(const char* path) {
    char prefix[16];
    if (::nfs::str::bytes::Find(path, ':') != nullptr) {
        ::nfs::memory::PlatformBlockTransfers::Clear(prefix, sizeof(prefix));
        const unsigned bytes = static_cast<unsigned>(
            ::nfs::str::bytes::Find(path, ':') - path) + 1;
        ::nfs::str::bytes::CopyPadded(prefix, path, bytes);
    } else {
        const char first = path[0];
        if (first != '/' && first != '\\') return FileSystem::Current()->devices;
        ::nfs::memory::PlatformBlockTransfers::Clear(prefix, sizeof(prefix));
        const char* const search = *FileSystem::Current()->searchPaths;
        const unsigned bytes = static_cast<unsigned>(
            ::nfs::str::bytes::Find(search, ':') - search) + 1;
        ::nfs::str::bytes::CopyPadded(prefix, search, bytes);
    }
    FileDeviceWorker* device = FileSystem::Current()->mountedDevices.head;
    while (device != nullptr) {
        auto* const driver = static_cast<FileDriver*>(device->driver);
        const char* const name = driver->Name();
        if (::nfs::str::LocaleText::CompareIgnoringCase(name, prefix) == 0) return device;
        device = device->nextSlot;
    }
    return nullptr;
}
int DeviceFiles::Open(FileDeviceWorker* device, const char* path, unsigned mode) {
    int extra = -1;
    int handle;
    if (device == FileSystem::Current()->devices) {
        int index = 0;
        if (FileSettings().searchPathCount <= 0) return -1;
        for (;;) {
            const char* const prefix = FileSystem::Current()->searchPaths[index];
            if (prefix == nullptr) return -1;
            device = DeviceForPath(prefix);
            if (device->running == 0) device->Start();
            char name[0x108];
            CopyText(name, prefix);
            __builtin_memcpy(name + TextLength(name),
                             Opaque(DevicePathSeparator()), 2);
            const unsigned length = TextLength(path) + 1;
            CopyBlock(name + TextLength(name), path, length);
            auto* const driver = static_cast<FileDriver*>(device->driver);
            handle = driver->Open(name, mode, &extra);
            if (handle != -1) break;
            ++index;
            if (index >= FileSettings().searchPathCount) return -1;
        }
    } else {
        auto* const driver = static_cast<FileDriver*>(device->driver);
        handle = driver->Open(path, mode, &extra);
        if (handle == -1) return -1;
    }
    if ((mode & 0x10000) != 0) {
        auto* const driver = static_cast<FileDriver*>(device->driver);
        driver->Close(handle);
        return 1;
    }
    FileHandleRecord* const file = FileSystem::AcquireHandle();
    file->handle = handle;
    file->device = device;
    auto* const driver = static_cast<FileDriver*>(device->driver);
    const auto size = driver->Size(handle);
    file->sizeLow = static_cast<unsigned>(size);
    file->sizeHigh = static_cast<unsigned>(size >> 32);
    file->state = file;
    if (extra != -1) file->state = reinterpret_cast<void*>(extra);
    return reinterpret_cast<int>(file);
}
void DeviceFiles::Close(FileHandleRecord* file) {
    auto* const driver = static_cast<FileDriver*>(file->device->driver);
    driver->Close(file->handle);
    FileSystem::ReleaseHandle(file);
}
void DeviceFiles::Report(FileHandleRecord* file, unsigned* position, unsigned* extent) {
    auto* const driver = static_cast<FileDriver*>(file->device->driver);
    const auto where = driver->Position(file->handle);
    position[0] = static_cast<unsigned>(where);
    position[1] = static_cast<unsigned>(where >> 32);
    extent[0] = file->sizeLow;
    extent[1] = file->sizeHigh;
}
unsigned char DeviceFiles::Query(const char* path, unsigned mode,
                                 unsigned* position, unsigned* extent) {
    FileDeviceWorker* const device = DeviceForPath(path);
    const int result = Open(device, path, mode | 0x20001);
    if (result == -1) {
        position[0] = 0;
        position[1] = 0;
        extent[0] = 0;
        extent[1] = 0;
        return 0;
    }
    auto* const file = reinterpret_cast<FileHandleRecord*>(result);
    Report(file, position, extent);
    Close(file);
    return 1;
}
unsigned long long DeviceFiles::AvailableBytes(const char* path) {
    auto* const driver = static_cast<FileDriver*>(DeviceForPath(path)->driver);
    return driver->AvailableBytes();
}
}  // namespace nfs::file
