#pragma once

#include "game/file/archives/texture_pack_chunk_loader.h"

namespace nfs::file {

struct TexturePackHeader;
struct StreamPackHeaderTables;
struct StreamPackPrefix;

// The stream owns two shared strings and links into the loaded-texture ring.
struct __attribute__((may_alias)) TexturePackHeaderStream {
    TexturePackHeaderStream* volatile next;
    TexturePackHeaderStream* volatile previous;
    const char* volatile name;
    const char* volatile file;
    unsigned volatile nameHash;
    TexturePackHeader* volatile header;
    unsigned volatile metadataCount;
    unsigned volatile word_1c;
};

// Observed prefix of kind 0x33310001, not an inferred allocation size.
struct __attribute__((may_alias)) TexturePackHeader {
    unsigned char unk_00[0x60];
    unsigned volatile key;
    unsigned char unk_64[8];
    unsigned volatile word_6c;
    TexturePackHeaderStream* volatile stream;
    void* volatile metadata;
    void* volatile auxiliary;
};
static_assert(sizeof(TexturePackHeaderStream) == 0x20);
static_assert(offsetof(TexturePackHeaderStream, previous) == 4);
static_assert(offsetof(TexturePackHeaderStream, name) == 8);
static_assert(offsetof(TexturePackHeaderStream, file) == 0x0c);
static_assert(offsetof(TexturePackHeaderStream, nameHash) == 0x10);
static_assert(offsetof(TexturePackHeaderStream, header) == 0x14);
static_assert(offsetof(TexturePackHeaderStream, metadataCount) == 0x18);
static_assert(offsetof(TexturePackHeaderStream, word_1c) == 0x1c);
static_assert(offsetof(TexturePackHeader, key) == 0x60);
static_assert(offsetof(TexturePackHeader, word_6c) == 0x6c);
static_assert(offsetof(TexturePackHeader, stream) == 0x70);
static_assert(offsetof(TexturePackHeader, metadata) == 0x74);
static_assert(offsetof(TexturePackHeader, auxiliary) == 0x78);

struct TextureHeaderLoadArguments;
struct TextureHeaderUnloadArguments;

class TexturePackHeaderBindings final {
public:
    // Loader slot +0x10 publishes the texture header and its borrowed tables.
    static void* ReadHeaderTables(StreamPackHeaderTables* query);
    // Loader slot +0x14 reuses its incoming pack word as Unload's chunk cell.
    static void UnloadPackHeader(StreamPackPrefix*) __attribute__((naked, noinline));

    // Returns the borrowed header or null on unequal table counts. Both named
    // and compatibility calls reuse their physical incoming argument cell.
    static TexturePackHeader* Load(TexturePackChunkPrefix* chunk)
        __attribute__((naked, noinline));
    // The caller discards the native provider's branch-dependent EAX residue.
    // This semantic operation makes no full-register reply guarantee.
    static void Unload(TexturePackChunkPrefix* chunk)
        __attribute__((naked, noinline));

private:
    static TexturePackHeader* LoadEntry(TextureHeaderLoadArguments* arguments)
        __attribute__((used, noinline));
    static void UnloadEntry(TextureHeaderUnloadArguments* arguments)
        __attribute__((used, noinline));
    // 5079D3 replaces the input with the allocated stream; own EH reads that
    // same physical cell on failure. Unload reuses its input for the scan end.
    static TexturePackHeader* LoadBorrowed(TextureHeaderLoadArguments& arguments)
        __attribute__((noinline, noipa));
    static void UnloadBorrowed(TextureHeaderUnloadArguments& arguments)
        __attribute__((noinline, noipa));
};

}  // namespace nfs::file
