#pragma once

#include "game/ai/pursuit/pursuit_activation_interfaces.h"

namespace nfs::ai::pursuitmode {
using SetFlag = void NFS_THISCALL(void*, unsigned);
struct PursuitTable {
    void* unk_00[4]; SetFlag* enable; copcar::Predicate* active;
};
struct StateTable {
    void* unk_00[17]; copcar::Object* name;
    void* unk_48[22]; SetFlag* enable; SetFlag* disable;
};
struct VehicleTable {
    void* unk_00; copcar::Object* owner; copcar::Object* state;
    void* unk_0c[22]; copcar::Object* target;
    void* unk_68[22]; copcar::Object* goal;
};
struct PendingActionTable { SetFlag* destroy; };
static_assert(offsetof(PursuitTable, enable) == 0x10);
static_assert(offsetof(PursuitTable, active) == 0x14);
static_assert(offsetof(StateTable, name) == 0x44);
static_assert(offsetof(StateTable, enable) == 0xa0);
static_assert(offsetof(StateTable, disable) == 0xa4);
static_assert(offsetof(VehicleTable, owner) == 4);
static_assert(offsetof(VehicleTable, state) == 8);
static_assert(offsetof(VehicleTable, target) == 0x64);
static_assert(offsetof(VehicleTable, goal) == 0xc0);
} // namespace nfs::ai::pursuitmode
