#pragma once
#include "core/original.h"
#include <cstddef>

namespace nfs::ai {
struct AIPursuit;
namespace jerk {
struct LevelSource;
using ReadLevel = long double NFS_THISCALL(LevelSource*);
struct LevelTable { void* unknown00[12]; ReadLevel* read; };
struct __attribute__((may_alias)) LevelSource { LevelTable* volatile table; };
struct Body;
using ReachLevel = LevelSource* NFS_THISCALL(Body*);
struct BodyTable { void* unknown00[21]; ReachLevel* reach; };
struct __attribute__((may_alias)) Body { BodyTable* volatile table; };
struct __attribute__((may_alias)) Target {
    unsigned char unknown00[0x10];
    volatile float position[3];
    Body* volatile body;
    unsigned char unknown20[0xc];
    unsigned char volatile active;
};
static_assert(offsetof(Target, position) == 0x10);
static_assert(offsetof(Target, body) == 0x1c);
static_assert(offsetof(Target, active) == 0x2c);
static_assert(offsetof(BodyTable, reach) == 0x54);
static_assert(offsetof(LevelTable, read) == 0x30);
}
// One raw stack word, native RET4. The front borrows its physical float cell.
void NFS_THISCALL UpdatePursuitJerk_419c30(AIPursuit*, unsigned elapsedWord);
struct PursuitJerkEntries {
    static void Run(AIPursuit*, volatile float* elapsed);
};
}
