#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

struct PointerSamplePacket;

// Native pointer sample storage embedded at FEngine +0x08.
struct __attribute__((may_alias)) PointerSampleState {
    int across;
    int down;
    int wheel;
    unsigned short previousFlags;
    unsigned short currentFlags;
    unsigned heldTimes[3];
    unsigned char unk_1c;
    unsigned char moved;
    unsigned char unk_1e[2];

    static void NFS_THISCALL Update(PointerSampleState* state, const short* sample,
                                    int elapsed);
    void UpdateBorrowed(PointerSamplePacket& packet);

private:
    using SampleWord = short __attribute__((may_alias));
    void PublishAxes(const volatile SampleWord* sample);
    void UpdateHeldTime(unsigned index, unsigned char bit, unsigned elapsed);
};

struct __attribute__((may_alias)) PointerSamplePacket {
    const short* volatile sample;
    volatile int elapsed;
};

static_assert(sizeof(PointerSampleState) == 0x20);
static_assert(offsetof(PointerSampleState, previousFlags) == 0x0c);
static_assert(offsetof(PointerSampleState, currentFlags) == 0x0e);
static_assert(offsetof(PointerSampleState, heldTimes) == 0x10);
static_assert(offsetof(PointerSampleState, moved) == 0x1d);
static_assert(sizeof(PointerSamplePacket) == 8);
static_assert(offsetof(PointerSamplePacket, elapsed) == 4);
}  // namespace nfs::frontend
