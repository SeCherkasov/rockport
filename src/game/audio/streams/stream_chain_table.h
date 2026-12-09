#pragma once
#include <cstddef>

namespace nfs::audio {
struct __attribute__((may_alias)) StreamChainNode {
    unsigned next;
    unsigned char unk_04[0x38];
    unsigned entries;
    unsigned controls;
    unsigned headerWords;
};
static_assert(offsetof(StreamChainNode, entries) == 0x3c);
static_assert(offsetof(StreamChainNode, controls) == 0x40);
static_assert(offsetof(StreamChainNode, headerWords) == 0x44);
static_assert(sizeof(StreamChainNode) == 0x48);
struct __attribute__((may_alias)) StreamChainEntry {
    unsigned unk_00;
    void (*finish)(void*);
};
static_assert(offsetof(StreamChainEntry, finish) == 4);

// Owns the slot-indexed chain heads, shared room tables and node resources.
class StreamChainTable final {
public:
    static void Open();
    static void Release();
    static void ReleaseSlot(int slot, void* node);
    static int Unlink(int slot, void* node);
private:
    static void ReleaseSlotIncoming(volatile unsigned* input);
};
} // namespace nfs::audio
