#pragma once

#include "game/file/legacy/streampack.h"

namespace nfs::file {

struct PackHeaderCallbackArguments;
struct TexturePackHeader;

struct __attribute__((may_alias)) StreamPackHeaderRangeQuery {
    const char* name;
    void* buffer;
    int offset;
    int size;
};
static_assert(sizeof(StreamPackHeaderRangeQuery) == 0x10);
static_assert(offsetof(StreamPackHeaderRangeQuery, buffer) == 4);
static_assert(offsetof(StreamPackHeaderRangeQuery, offset) == 8);
static_assert(offsetof(StreamPackHeaderRangeQuery, size) == 0xc);

// Writable packet for loader slot +0x10 (one cdecl stack argument).
// Both providers borrow the input buffer. The solid provider publishes its
// registration pointer at +0x18 and, when present, its secondary pointers
// at +0x20/+0x24; the common consumer interprets these as raw DWORDs.
struct __attribute__((may_alias)) StreamPackHeaderTables {
    const char* name;
    void* buffer;
    unsigned headerReady;
    StreamPackPrefix* pack;
    void* records;
    unsigned recordCountWord;
    unsigned word_18;
    TexturePackHeader* textureHeader;
    unsigned resourceOffset;
    unsigned resourceSize;
};
static_assert(sizeof(StreamPackHeaderTables) == 0x28);
static_assert(offsetof(StreamPackHeaderTables, buffer) == 4);
static_assert(offsetof(StreamPackHeaderTables, headerReady) == 8);
static_assert(offsetof(StreamPackHeaderTables, pack) == 0xc);
static_assert(offsetof(StreamPackHeaderTables, records) == 0x10);
static_assert(offsetof(StreamPackHeaderTables, recordCountWord) == 0x14);
static_assert(offsetof(StreamPackHeaderTables, word_18) == 0x18);
static_assert(offsetof(StreamPackHeaderTables, textureHeader) == 0x1c);
static_assert(offsetof(StreamPackHeaderTables, resourceOffset) == 0x20);
static_assert(offsetof(StreamPackHeaderTables, resourceSize) == 0x24);

class StreamPackHeaderLoading final {
public:
    // Both fixed loaders derive the range from the same three-chunk prefix.
    static unsigned QueryHeaderRange(StreamPackHeaderRangeQuery* query);

    // Queue callbacks are cdecl (source, unused, pack). The source cell is
    // borrowed because Phase1 reads it again after query/free/queue callbacks.
    static void HeaderRead(void* source, unsigned unused, StreamPackPrefix* pack)
        __attribute__((naked, noinline));
    static void HeaderExpanded(void* source, unsigned unused, StreamPackPrefix* pack)
        __attribute__((naked, noinline));
    // ResourceFile completion carries the pack address as one raw DWORD.
    // These semantic callbacks make no guarantee about a discarded EAX residue.
    static void ResourceLoaded(unsigned packWord);

private:
    static void HeaderReadEntry(PackHeaderCallbackArguments* arguments)
        __attribute__((used, noinline, noipa));
    static void HeaderExpandedEntry(PackHeaderCallbackArguments* arguments)
        __attribute__((used, noinline, noipa));
};

}  // namespace nfs::file
