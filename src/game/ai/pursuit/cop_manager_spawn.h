#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::ai::cop {
// 431460 captures name once, but reads pursuit only after the two hashes or
// vehicle acquisition. This view borrows the original two incoming words.
struct __attribute__((may_alias)) NamedSpawnArguments {
    void* volatile pursuit;
    const char* volatile name;
};
static_assert(sizeof(NamedSpawnArguments) == 8);
static_assert(offsetof(NamedSpawnArguments, name) == 4);

// Only these two flags are read by 42EA90, after acquiring the vehicle.
struct __attribute__((may_alias)) SpawnGameState {
    unsigned char unk_0[0x111];
    volatile unsigned char unk_111;
    unsigned char unk_112[0x1a2];
    volatile unsigned char racing;
};
static_assert(offsetof(SpawnGameState, unk_111) == 0x111);
static_assert(offsetof(SpawnGameState, racing) == 0x2b4);
}

namespace nfs::ai {
// Raw EAX is retained at these native boundaries; callers interpret AL.
unsigned NFS_THISCALL SpawnPursuitCar_42ea90(void*, void*);
unsigned NFS_THISCALL AICopManager_SpawnCopCarNow(void*, void*);
unsigned NFS_THISCALL SpawnByName_431460(void*, void*, const char*);
}
