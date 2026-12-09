#pragma once
#include "game/file/streams/stream.h"

namespace nfs::file {
class StreamRegistry {
public:
    static int Initialize();
    static void Shutdown();
    static int Count();
    static Stream*& Record(int index);
    // Returns a record with its section still held; the caller must unlock it.
    static Stream* Acquire();
    static void Lock(Stream* stream);
    static void Unlock(Stream* stream);
    static void LockAt(int index, Stream* stream);
    static void UnlockAt(int index, Stream* stream);
    static int FlushAll(int mode);
    static int FlushOutputStreams();
    static int CloseAll();

private:
    static Stream**& Table();
    static int& SlotCount();
};
}  // namespace nfs::file
