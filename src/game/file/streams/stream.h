#pragma once

#include <cstddef>

namespace nfs::file {
// Binary stream records are also used by the game's formatters. The two-byte
// fallback buffer shares storage with the original DWORD character view.
struct Stream {
    char* ptr;
    int count;
    char* base;
    int flag;
    int file;
    union { int charbuf; char inlinebuf[2]; };
    int bufsiz;
    char* tmpname;
};
static_assert(sizeof(Stream) == 0x20);
static_assert(sizeof(int) == 4 && sizeof(void*) == 4);
static_assert(offsetof(Stream, ptr) == 0x00);
static_assert(offsetof(Stream, count) == 0x04);
static_assert(offsetof(Stream, base) == 0x08);
static_assert(offsetof(Stream, flag) == 0x0c);
static_assert(offsetof(Stream, file) == 0x10);
static_assert(offsetof(Stream, charbuf) == 0x14);
static_assert(offsetof(Stream, inlinebuf) == 0x14);
static_assert(offsetof(Stream, bufsiz) == 0x18);
static_assert(offsetof(Stream, tmpname) == 0x1c);

// All functions take borrowed records. Closing releases their buffer and
// descriptor; the registry separately owns dynamically allocated records.
struct StreamPushbackArguments;
struct StreamLockedPushbackArguments;
struct StreamOpenArguments;
struct StreamCloseArguments;
struct StreamTransferArguments;

class StreamService {
public:
    static unsigned Read(void* buffer, unsigned size, unsigned count, Stream* stream);
    static unsigned Write(const void* buffer, unsigned size, unsigned count, Stream* stream);
    static Stream* Open(const char* filename, const char* mode, int sharing);
    static Stream* OpenDefaultSharing(const char* filename, const char* mode);
    static int PushBackByte(int value, Stream* stream);
    static int PushBackByteLocked(int value, Stream* stream);
    static int Close(Stream* stream);
    static int CloseLocked(Stream* stream);
private:
    static int CloseIncoming(const volatile StreamCloseArguments& input);
    static int CloseLockedIncoming(const volatile StreamCloseArguments& input);
    static unsigned ReadIncoming(const volatile StreamTransferArguments& input);
    static unsigned WriteIncoming(const volatile StreamTransferArguments& input);
    static Stream* OpenIncoming(const volatile StreamOpenArguments& input);
    static int PushBackLockedIncoming(const volatile StreamLockedPushbackArguments& input);
    static int PushBackIncoming(const volatile StreamPushbackArguments& input);
};
}  // namespace nfs::file
