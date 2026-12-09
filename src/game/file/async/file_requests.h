#pragma once
#include "game/file/async/operation.h"

namespace nfs::file {
// Public asynchronous requests allocate from the shared operation pool and
// return its serial handle. Collection remains FileOperations' responsibility.
class FileRequests {
public:
    static unsigned Open(const char* name, unsigned mode, unsigned priority, unsigned user);
    static unsigned Exists(const char* name, unsigned priority, unsigned user);
    static unsigned Remove(const char* name, unsigned priority, unsigned user);
    static unsigned Close(FileHandleRecord* file, unsigned priority, unsigned user);
    static unsigned Read(FileHandleRecord* file, unsigned position, void* buffer,
                         unsigned bytes, unsigned priority, unsigned user);
    static unsigned Read64(FileHandleRecord* file, unsigned positionLow,
                           unsigned positionHigh, void* buffer, unsigned countLow,
                           unsigned countHigh, unsigned priority, unsigned user);
    static unsigned Write(FileHandleRecord* file, unsigned position, void* buffer,
                          unsigned bytes, unsigned priority, unsigned user);
    static unsigned Size(FileHandleRecord* file, unsigned priority, unsigned user);
};
}  // namespace nfs::file
