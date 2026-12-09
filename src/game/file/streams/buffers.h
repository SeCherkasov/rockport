#pragma once
#include "game/file/streams/stream.h"

namespace nfs::file {
struct StreamBufferArgument;
struct StreamBufferPair;

// Owns allocated buffers, inline fallbacks and temporary console views.
// Fill and WriteByte operate while their caller holds the stream lock.
class StreamBuffers {
public:
    // Opening a stream also contributes to the runtime buffer counter.
    static void RecordRequest();
    static void Allocate(Stream* stream);
    static void Release(Stream* stream);
    static int Fill(Stream* stream);
    static int WriteByte(int character, Stream* stream);
    static int BeginConsole(Stream* stream);
    static void EndConsole(int buffered, Stream* stream);
private:
    static void AllocateIncoming(const volatile StreamBufferArgument& input);
    static void ReleaseIncoming(const volatile StreamBufferArgument& input);
    static int FillIncoming(const volatile StreamBufferArgument& input);
    static int WriteIncoming(const volatile StreamBufferPair& input);
    static int BeginIncoming(const volatile StreamBufferArgument& input);
    static void EndIncoming(const volatile StreamBufferPair& input);
};
}  // namespace nfs::file
