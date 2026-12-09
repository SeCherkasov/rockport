#pragma once

namespace nfs::replay {
struct ReplayPrintArguments;

// The shared tagged-byte stream used while replay print records are drained.
class ReplayPrintStream {
public:
    static int Read(unsigned char* output, int limit, int channel);
    static int ReadIncoming(volatile ReplayPrintArguments& incoming);
    static void DrainFile();
};
} // namespace nfs::replay
