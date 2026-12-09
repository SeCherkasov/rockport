#pragma once
#include <cstddef>
#include "game/stl/lists/listlink.h"
namespace nfs::render {
// Reset50D190/194 writes BYTE26 and DWORD28, then follows +0. The same
// root +380 ring is unlinked at50C580..588 through both link words.
struct WorldEffectResetPrefix {
    ::nfs::stl::ListLinkPrefix links;
    unsigned char unk_08[30];
    unsigned char field_26;
    unsigned char unk_27[1];
    unsigned field_28;
};
// The pair's +4 pointee in50D1C0. +10 is passed to CopyMatrix444FE0;
// keep its byte representation opaque, without an array-domain claim.
struct WorldEffectItemPrefix {
    unsigned key;
    unsigned char unk_04[4];
    unsigned short count;
    unsigned char unk_0A[2];
    void* group;
    unsigned char unk_10[64];
};
// Lookup50BF41/50C001 reads the map node's returned value at +10.
// The links/key/colour bytes remain outside this proven value prefix.
struct EmitterLookupValuePrefix {
    unsigned char unk_00[16];
    void* value;
};
static_assert(sizeof(void*) == 4);
static_assert(offsetof(WorldEffectResetPrefix, field_26) == 0x26);
static_assert(offsetof(WorldEffectResetPrefix, field_28) == 0x28);
static_assert(sizeof(WorldEffectResetPrefix) == 0x2C);
static_assert(offsetof(WorldEffectItemPrefix, key) == 0);
static_assert(offsetof(WorldEffectItemPrefix, count) == 8);
static_assert(offsetof(WorldEffectItemPrefix, group) == 0xC);
static_assert(offsetof(WorldEffectItemPrefix, unk_10) == 0x10);
static_assert(sizeof(WorldEffectItemPrefix) == 0x50);
static_assert(offsetof(EmitterLookupValuePrefix, value) == 0x10);
}  // namespace nfs::render
