#pragma once

#include <cstddef>

namespace nfs::audio {

using AemsCallback = void (*)();

struct AemsCallbackTables {
    AemsCallback openEntry[4];
    AemsCallback stopPlayer[4];
    AemsCallback pausePlayer[4];
    AemsCallback resumePlayer[4];
    AemsCallback advancePlayer[4];
    AemsCallback moduleRelocation[40];
};

static_assert(sizeof(AemsCallback) == 4);
static_assert(alignof(AemsCallbackTables) == 4);
static_assert(sizeof(AemsCallbackTables) == 0xf0);
static_assert(offsetof(AemsCallbackTables, openEntry) == 0x00);
static_assert(offsetof(AemsCallbackTables, stopPlayer) == 0x10);
static_assert(offsetof(AemsCallbackTables, pausePlayer) == 0x20);
static_assert(offsetof(AemsCallbackTables, resumePlayer) == 0x30);
static_assert(offsetof(AemsCallbackTables, advancePlayer) == 0x40);
static_assert(offsetof(AemsCallbackTables, moduleRelocation) == 0x50);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern AemsCallbackTables aemsCallbackTables __asm__("group_0090BBF0");
#endif

inline AemsCallbackTables& AemsCallbacks() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return aemsCallbackTables;
#else
    return *reinterpret_cast<AemsCallbackTables*>(0x0090bbf0u);
#endif
}

}  // namespace nfs::audio
