#pragma once

#include "game/file/streams/stream.h"

namespace nfs::file {
struct StreamRecordArguments;

// Unlocked element transfers. The caller owns synchronization; each operation
// reports complete elements while retaining the original wrapping byte budget.
class StreamRecords {
public:
    static unsigned Read(void* destination, unsigned size, unsigned count, Stream* stream);
    static unsigned Write(const void* source, unsigned size, unsigned count, Stream* stream);
private:
    static unsigned TransferIncoming(const volatile StreamRecordArguments& input, bool writing);
};
} // namespace nfs::file
