#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::ai::traffic {
using Object = void* NFS_THISCALL(void*);
using Word = unsigned NFS_THISCALL(void*);
using Integer = int NFS_THISCALL(void*);
using Scalar = long double NFS_THISCALL(void*);
using Predicate = unsigned char NFS_THISCALL(void*);
using SetMode = void NFS_THISCALL(void*, int);
struct ActorTable {
    void* unknown00; Object* identity;
    void* unknown08[15]; Object* kind;
    void* unknown48[4]; Integer* mode;
};
struct IdentityTable { void* unknown00[28]; Word* key; };
struct OwnerTable { void* unknown00[21]; Object* navigator; };
struct VehicleTable {
    void* unknown00[18]; Object* tuning;
    void* unknown4c; SetMode* mode;
    void* unknown54[12]; Scalar* speed;
    void* unknown88[6]; Object* road;
};
struct RoadTable { void* unknown00[10]; Predicate* finished; };
struct OtherVehicleTable {
    void* unknown00[22]; Integer* kind;
    void* unknown5c[15]; Scalar* speed;
};
struct __attribute__((may_alias)) Tuning {
    unsigned unknown00[30]; volatile int traffic;
    unsigned unknown7c; volatile int avoidance;
};
struct __attribute__((may_alias)) SpeedMessage {
    unsigned unknown00[3]; volatile unsigned key;
    volatile float minimum; volatile float maximum; volatile unsigned overrideSpeed;
};
struct __attribute__((may_alias)) Collision {
    unsigned unknown00[7]; volatile unsigned kind;
    unsigned point[3]; unsigned unknown2c[4];
    volatile unsigned first; unsigned unknown40[3]; volatile unsigned second;
};
struct __attribute__((may_alias)) LevelData {
    unsigned unknown00[35]; volatile float minimum;
    unsigned unknown90; volatile float maximum;
};
struct __attribute__((may_alias)) Levels {
    unsigned unknown00[2]; const volatile LevelData* volatile data;
};
template<class Table> const Table& TableOf(void* object) {
    return **reinterpret_cast<const Table* const volatile*>(object);
}
static_assert(offsetof(ActorTable, identity) == 4);
static_assert(offsetof(ActorTable, kind) == 0x44);
static_assert(offsetof(ActorTable, mode) == 0x58);
static_assert(offsetof(IdentityTable, key) == 0x70);
static_assert(offsetof(OwnerTable, navigator) == 0x54);
static_assert(offsetof(VehicleTable, tuning) == 0x48);
static_assert(offsetof(VehicleTable, mode) == 0x50);
static_assert(offsetof(VehicleTable, speed) == 0x84);
static_assert(offsetof(VehicleTable, road) == 0xa0);
static_assert(offsetof(RoadTable, finished) == 0x28);
static_assert(offsetof(OtherVehicleTable, kind) == 0x58);
static_assert(offsetof(OtherVehicleTable, speed) == 0x98);
static_assert(offsetof(Tuning, traffic) == 0x78);
static_assert(offsetof(Tuning, avoidance) == 0x80);
static_assert(offsetof(SpeedMessage, key) == 0xc);
static_assert(offsetof(Collision, point) == 0x20);
static_assert(offsetof(Collision, first) == 0x3c);
static_assert(offsetof(Collision, second) == 0x4c);
static_assert(offsetof(LevelData, minimum) == 0x8c);
static_assert(offsetof(LevelData, maximum) == 0x94);
static_assert(offsetof(Levels, data) == 8);
}  // namespace nfs::ai::traffic

static_assert(offsetof(nfs::ai::traffic::SpeedMessage, minimum) == 0x10);
static_assert(offsetof(nfs::ai::traffic::SpeedMessage, maximum) == 0x14);
static_assert(offsetof(nfs::ai::traffic::SpeedMessage, overrideSpeed) == 0x18);
static_assert(offsetof(nfs::ai::traffic::Collision, kind) == 0x1c);
