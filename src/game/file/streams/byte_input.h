#pragma once
#include "game/file/streams/stream.h"

namespace nfs::file {
struct StreamByteInputArguments;
class StreamByteInput final {
public:
    static int Read(Stream* stream);
    // Same byte protocol; preserves the parser-facing diagnostic location.
    static int ReadAgain(Stream* stream);
private:
    static int ReadIncoming(const volatile StreamByteInputArguments& input, int reportLine);
};
}  // namespace nfs::file
