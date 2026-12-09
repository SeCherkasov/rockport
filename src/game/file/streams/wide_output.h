#pragma once
#include "game/file/streams/stream.h"

namespace nfs::file {
struct StreamWideOutputArguments;
class StreamWideOutput final {
public:
    static unsigned short Put(unsigned short character, Stream* stream);
    // The caller holds the stream section for these two operations.
    static unsigned short PutUnlocked(int character, Stream* stream);
    static unsigned DrainAndPut(int character, Stream* stream);
private:
    static unsigned short PutIncoming(const volatile StreamWideOutputArguments& input);
    static unsigned short WriteIncoming(const volatile StreamWideOutputArguments& input);
    static unsigned DrainIncoming(const volatile StreamWideOutputArguments& input);
};
}  // namespace nfs::file
