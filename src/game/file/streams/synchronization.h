#pragma once
#include "game/file/streams/stream.h"

namespace nfs::file {
struct StreamSynchronizationArguments;

class StreamSynchronization {
public:
    // Null flushes dirty output streams. A single stream is locked until done.
    static int Flush(Stream* stream);
    // These operations require the caller to hold the stream's section.
    static int FlushAndCommit(Stream* stream);
    static int DrainBuffer(Stream* stream);
private:
    static int FlushIncoming(const volatile StreamSynchronizationArguments& input);
    static int CommitIncoming(const volatile StreamSynchronizationArguments& input);
};
}  // namespace nfs::file
