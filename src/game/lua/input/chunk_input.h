#pragma once

#include <cstddef>

namespace nfs::file { struct Stream; }
namespace nfs::lua {
struct ValueStack;
struct ChunkInitArguments;
struct ChunkReadArguments;
struct FileReadArguments;

// Readers lend a chunk until their next invocation. A null chunk leaves the
// caller's size cell unspecified; the stream must test the pointer first.
using ChunkReader = const unsigned char*(ValueStack*, void*, unsigned*);

struct __attribute__((may_alias)) ChunkInputStream {
    unsigned volatile remaining;
    const unsigned char* volatile cursor;
    ChunkReader* volatile reader;
    void* volatile context;
    unsigned volatile unk_10;

    static ChunkInputStream* __attribute__((naked, noipa)) Initialize(
        ChunkInputStream*, ChunkReader*, void*, unsigned);
    static int __attribute__((naked, noipa)) Refill(ChunkInputStream*);
    static int __attribute__((naked, noipa)) Lookahead(ChunkInputStream*);
    // Returns the bytes still missing, with zero denoting a complete read.
    static unsigned __attribute__((naked, noipa)) Read(
        ChunkInputStream*, void*, unsigned);

private:
    static ChunkInputStream* InitializeArguments(ChunkInitArguments&);
    static int RefillArguments(unsigned volatile*);
    static int LookaheadArguments(unsigned volatile*);
    static unsigned ReadArguments(ChunkReadArguments&);
};
static_assert(offsetof(ChunkInputStream, remaining) == 0);
static_assert(offsetof(ChunkInputStream, cursor) == 4);
static_assert(offsetof(ChunkInputStream, reader) == 8);
static_assert(offsetof(ChunkInputStream, context) == 0xc);
static_assert(offsetof(ChunkInputStream, unk_10) == 0x10);
static_assert(sizeof(ChunkInputStream) == 0x14);

struct __attribute__((may_alias)) FileChunkReader {
    nfs::file::Stream* volatile stream;
    unsigned char buffer[0x200];

    static const unsigned char* __attribute__((naked, noipa)) Read(
        ValueStack*, void*, unsigned*);
private:
    static const unsigned char* ReadArguments(FileReadArguments&);
};
static_assert(offsetof(FileChunkReader, buffer) == 4);
static_assert(sizeof(FileChunkReader) == 0x204);

struct __attribute__((may_alias)) BufferChunkReader {
    const unsigned char* volatile bytes;
    unsigned volatile length;

    static const unsigned char* Take(ValueStack*, void*, unsigned*);
};
static_assert(offsetof(BufferChunkReader, length) == 4);
static_assert(sizeof(BufferChunkReader) == 8);
}  // namespace nfs::lua
