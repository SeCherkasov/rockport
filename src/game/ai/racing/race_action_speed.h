#pragma once

#include "game/ai/racing/race_action_potentials.h"
#include "game/world/roads/wroadnav.h"

namespace nfs::ai::race_speed {
using race_potentials::Live;
using race_potentials::Scalar;
using race_potentials::LowByte;
using race_potentials::CurrentRace;
using race_potentials::RaceState;
using race_potentials::Mode;
using Query = void* NFS_THISCALL(void*);
using Point = const float* NFS_THISCALL(void*);
using Heading = void NFS_THISCALL(void*, float*);
using FindFn = unsigned char NFS_THISCALL(void*, void**);
struct __attribute__((may_alias)) DriverTable {
    void* unk_00[18]; Query* navigator;
    void* unk_4c[6]; Query* target;
    void* unk_68[11]; Query* attributes;
    void* unk_98[2]; Query* mode;
};
struct __attribute__((may_alias)) BodyTable {
    void* unk_00[8]; Point* position;
    void* unk_24[4]; Heading* heading;
};
struct __attribute__((may_alias)) Driver { DriverTable* volatile table; };
struct __attribute__((may_alias)) Body { BodyTable* volatile table; };
struct __attribute__((may_alias)) Target {
    unsigned char unk_00[0x10]; float position[3];
};
struct __attribute__((may_alias)) AttributeHandle {
    unsigned unk_00[2]; void* volatile data;
};
struct __attribute__((may_alias)) AttributeCap {
    unsigned unk_00[2]; float speed;
};
static_assert(offsetof(DriverTable, navigator) == 0x48);
static_assert(offsetof(DriverTable, target) == 0x64);
static_assert(offsetof(DriverTable, attributes) == 0x94);
static_assert(offsetof(DriverTable, mode) == 0xa0);
static_assert(offsetof(BodyTable, heading) == 0x34);
static_assert(offsetof(Target, position) == 0x10);
static_assert(offsetof(AttributeHandle, data) == 8);
static_assert(offsetof(AttributeCap, speed) == 8);
inline Driver* Driving(AIActionRace& action) { return static_cast<Driver*>(Live(action.field_40)); }
inline Body* BodyOf(AIActionRace& action) { return static_cast<Body*>(Live(action.field_48)); }
}  // namespace nfs::ai::race_speed
