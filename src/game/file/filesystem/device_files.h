#pragma once
#include "game/file/filesystem/system.h"

namespace nfs::file {
// Physical driver calls and the file-handle pool share one boundary. Callers
// use typed records; compatibility entries alone carry the old register ABI.
class DeviceFiles {
public:
    static FileDeviceWorker* DeviceForPath(const char* path);
    static int Open(FileDeviceWorker* device, const char* path, unsigned mode);
    static void Close(FileHandleRecord* file);
    static void Report(FileHandleRecord* file, unsigned* position, unsigned* extent);
    static unsigned char Query(const char* path, unsigned mode, unsigned* position, unsigned* extent);
    static unsigned long long AvailableBytes(const char* path);
};
}  // namespace nfs::file
