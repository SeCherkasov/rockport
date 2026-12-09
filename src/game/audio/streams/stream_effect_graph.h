#pragma once

#include <cstddef>

namespace nfs::audio {

// The record retains the packed header. Its last active channel selects the
// node/link counts; nodes and channel routes are allocated from the audio arena.
struct __attribute__((may_alias)) StreamEffectRecord {
    StreamEffectRecord* next;
    unsigned packedHeader[14];
    void** nodes;
    void** channelRoutes;
    int initialChannelCount;
    int activeChannelCount;
    unsigned stagesBeforeSource;
    float channelGain[6];
    float targetGain[6];
    unsigned cursor;
};
static_assert(offsetof(StreamEffectRecord, nodes) == 0x3c);
static_assert(offsetof(StreamEffectRecord, activeChannelCount) == 0x48);
static_assert(offsetof(StreamEffectRecord, channelGain) == 0x50);
static_assert(sizeof(StreamEffectRecord) == 0x84);

class StreamEffectGraphBuilder final {
public:
    // The second word is unused. Keep all four ABI words: the original record
    // formal becomes writable traversal scratch after its pointer is held.
    static void Build(unsigned rate, const void* source, int scratch,
                      StreamEffectRecord* record);
private:
    static void BuildIncoming(volatile unsigned* incoming);
};

} // namespace nfs::audio
