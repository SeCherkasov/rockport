#pragma once

#include <cstddef>

namespace nfs::file {

struct __attribute__((may_alias)) SolidListChunk {
    unsigned volatile tag;
    unsigned volatile payloadBytes;
};
struct __attribute__((may_alias)) SolidStreamingPack {
    unsigned char unk_00[0x3c];
    void* volatile section;
};
static_assert(sizeof(SolidListChunk) == 8);
static_assert(offsetof(SolidListChunk, payloadBytes) == 4);
static_assert(offsetof(SolidStreamingPack, section) == 0x3c);

struct SolidStreamingLoadArguments;
struct SolidStreamingReleaseArguments;
struct StreamPackPrefix;

// Associates list children and streamed bodies with their borrowed section.
// Header storage and object retirement remain with the existing providers.
class SolidListChunkBindings final {
public:
    // Full 0/1 tag acceptance, including empty accepted lists.
    static int LoadList(SolidListChunk* chunk);
    static int UnloadList(SolidListChunk* chunk);
    // Detach all sections in a header and return the last detached section.
    static void* UnloadHeader(SolidListChunk* chunk) __attribute__((naked));
    // The fixed loader replaces its incoming pack word with the header.
    static void UnloadPackHeader(StreamPackPrefix*) __attribute__((naked, noinline));
    // Both named and compatibility calls borrow their actual incoming words:
    // pack is read after swap/walk, or pack/reply after lookup, respectively.
    // These semantic void callbacks do not promise a meaningful full EAX reply.
    static void LoadStreamingEntry(SolidListChunk*, void*, SolidStreamingPack*)
        __attribute__((naked, noinline));
    static void ReleaseStreamingEntry(void*, const unsigned*, SolidStreamingPack*)
        __attribute__((naked, noinline));

private:
    static unsigned long long PrepareHeaderChild(
        SolidListChunk* child, unsigned end, void* volatile* outgoing);
    static SolidListChunk* AdvanceHeaderChild(SolidListChunk* child);
    static void PublishHeaderRetirementCount(unsigned heldCount);
    static void LoadEntry(SolidStreamingLoadArguments*) __attribute__((used, noinline));
    static void ReleaseEntry(SolidStreamingReleaseArguments*) __attribute__((used, noinline));
    static void LoadBorrowed(SolidStreamingLoadArguments&) __attribute__((noinline, noipa));
    static void ReleaseBorrowed(SolidStreamingReleaseArguments&) __attribute__((noinline, noipa));
};

}  // namespace nfs::file
