#pragma once

#include "game/sim/effect.h"

namespace nfs::sim {
struct EffectCollectionEntries;
struct EffectCollection;

struct __attribute__((may_alias)) EffectRingLink {
    EffectRingLink* volatile next;
    EffectRingLink* volatile previous;
};

struct __attribute__((may_alias)) IndexedEffect {
    SimEffect effect;
    unsigned volatile key;
};

struct __attribute__((may_alias)) EffectAttributes {
    unsigned unknown00;
    unsigned volatile kind;
};

struct __attribute__((may_alias)) EffectCollectionTable {
    void* unknown00[3];
    using QueryEntry = void* NFS_THISCALL(EffectCollection*);
    QueryEntry* volatile source;
    void* unknown10[13];
    QueryEntry* volatile attributes;
};

// This is the observed prefix of the collection's enclosing object, not a
// separately allocated container. Each effect links through its +0x18 pair.
struct __attribute__((may_alias)) EffectCollection {
    EffectCollectionTable* volatile table;
    unsigned char unknown04[0x54];
    EffectRingLink effects;

    void Apply(unsigned key, void* first, const void* origin,
               const void* heading, unsigned flag);

private:
    friend struct EffectCollectionEntries;
    void ApplyArguments(volatile unsigned* arguments);
};

static_assert(sizeof(EffectRingLink) == 8);
static_assert(offsetof(EffectRingLink, previous) == 4);
static_assert(offsetof(IndexedEffect, effect) == 0);
static_assert(offsetof(IndexedEffect, key) == 0x58);
static_assert(sizeof(IndexedEffect) == 0x5c);
static_assert(offsetof(SimEffect, ringNext) == 0x18);
static_assert(offsetof(SimEffect, ringPrevious) == 0x1c);
static_assert(offsetof(EffectAttributes, kind) == 4);
static_assert(offsetof(EffectCollectionTable, source) == 0xc);
static_assert(offsetof(EffectCollectionTable, attributes) == 0x44);
static_assert(offsetof(EffectCollection, effects) == 0x58);
static_assert(sizeof(EffectCollection) == 0x60);
}  // namespace nfs::sim
