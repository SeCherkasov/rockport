#pragma once

#include <cstddef>

namespace nfs::memory {

struct ObjPoolNode {
    ObjPoolNode* next;
};

struct PoolLink {
    PoolLink* next;
    PoolLink* previous;
};

struct SlotPool;

// The 0x20-byte prefix used by class-specific allocation/free entries.
// SlotPool embeds it without extending sizeof(ObjPool).
struct ObjPool {
    PoolLink tracking;
    SlotPool* nextBlock;
    unsigned tag;
    ObjPoolNode* head;
    unsigned flags;
    int count;
    int peak;

    // The original entry points take the pool as the first cdecl stack word.
    static void* TakeFreeFrom(ObjPool* pool);
    // Return the held pool even when a write aliases its published slot.
    static ObjPool* ReleaseObjectTo(ObjPool* pool, void* block);
    static ObjPool* ReleaseChainTo(ObjPool* pool, void* chain, ObjPoolNode** tail);

    void* TakeFree() { return TakeFreeFrom(this); }
    ObjPool* ReleaseObject(void* block) { return ReleaseObjectTo(this, block); }
    void ReleaseChain(void* chain, ObjPoolNode** tail) {
        ReleaseChainTo(this, chain, tail);
    }
    template <unsigned Identity>
    static ObjPool* ReleasePublishedStorage(void* block)
        __attribute__((noipa, no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    // The installed audio hook transports the same pool word as an int.
    template <unsigned Identity>
    static int ReleasePublishedCallback(void* block)
        __attribute__((noipa, no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
};

static_assert(sizeof(ObjPoolNode) == 4);
static_assert(sizeof(PoolLink) == 8);
static_assert(offsetof(ObjPool, tracking) == 0);
static_assert(offsetof(ObjPool, nextBlock) == 8);
static_assert(offsetof(ObjPool, tag) == 0xc);
static_assert(offsetof(ObjPool, head) == 0x10);
static_assert(offsetof(ObjPool, flags) == 0x14);
static_assert(offsetof(ObjPool, count) == 0x18);
static_assert(offsetof(ObjPool, peak) == 0x1c);
static_assert(sizeof(ObjPool) == 0x20);

}  // namespace nfs::memory
