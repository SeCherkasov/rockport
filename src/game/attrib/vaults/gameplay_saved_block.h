#pragma once

#include "core/original.h"

namespace nfs::attrib {
// These are views of the observed saved image, not runtime manager fields.
struct __attribute__((may_alias)) GameplaySavedHeader {
    unsigned digest[4];
    unsigned magic;
    unsigned version;
    unsigned states;
    unsigned timers;
    unsigned milestoneInfo;
    unsigned milestones;
    unsigned speedTraps;
    unsigned unk_2c;
    unsigned counterBits;
    unsigned binBytes;
    unsigned words;
    unsigned char unk_3c[0x44];
};
struct __attribute__((may_alias)) GameplaySavedState {
    unsigned key;
    unsigned size;
};
static_assert(sizeof(GameplaySavedHeader) == 0x80);
static_assert(sizeof(GameplaySavedState) == 8);
}

namespace nfs::frontend {
unsigned NFS_THISCALL PackGameBlock_5f7410(void*, void*, unsigned);
unsigned NFS_THISCALL GManager_LoadGameplayData(void*, void*, unsigned);
}
