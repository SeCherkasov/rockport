#pragma once
#include "core/original.h"
#include <cstddef>
#include "game/math/calculation.h"

namespace nfs::ai::heli {
struct Point { float x, y, z; };
using Object = void* NFS_THISCALL(void*);
using Vector = const float* NFS_THISCALL(void*);
using Fill = void NFS_THISCALL(void*, float*);
using Aim = void NFS_THISCALL(void*, const float*);
using PointValue = void NFS_THISCALL(void*, Point);
using Scalar = math::Calculation NFS_THISCALL(void*);
using Predicate = unsigned char NFS_THISCALL(void*);
using SetScalar = void NFS_THISCALL(void*, float);
using SetInteger = void NFS_THISCALL(void*, int);
using Signal = void NFS_THISCALL(void*);
struct DriverTable {
    void* unknown00[11]; SetInteger* command;
    void* unknown30[2]; SetScalar* speed; Aim* destination;
    void* unknown40[9]; Object* holder;
    void* unknown68[14]; Object* pursued;
};
struct TargetTable {
    void* unknown00[8]; Vector* position; Vector* velocity;
    Predicate* searching; Scalar* speed;
    void* unknown30; Fill* facing; Fill* side;
};
struct CameraTable {
    void* unknown00[3]; PointValue* point;
    void* unknown10; Aim* velocity;
    void* unknown18; Aim* remember;
    void* unknown20[2]; Aim* destination;
};
struct OwnerTable { void* unknown00[21]; Object* body; };
struct SessionTable { void* unknown00; Object* owner; };
struct PursuedTable {
    void* unknown00[14]; Vector* position;
    void* unknown3c[56]; Predicate* close;
};
struct ResolvedTable { void* unknown00[4]; Object* resolve; };
struct CollisionPartyTable { void* unknown00[9]; Predicate* active; };
struct VoiceTable {
    void* unknown00[36]; SetInteger* event;
    void* unknown94[25]; Signal* skid;
};
struct __attribute__((may_alias)) Collision {
    unsigned unknown00[7]; volatile unsigned kind;
    unsigned unknown20[7]; volatile unsigned first;
    unsigned unknown40[3]; volatile unsigned second;
};
template<class Table> const Table& TableOf(void* object) {
    return **reinterpret_cast<const Table* const volatile*>(object);
}
static_assert(sizeof(Point) == 12);
#if !defined(__x86_64__)
static_assert(offsetof(DriverTable, command) == 0x2c);
static_assert(offsetof(DriverTable, speed) == 0x38);
static_assert(offsetof(DriverTable, destination) == 0x3c);
static_assert(offsetof(DriverTable, holder) == 0x64);
static_assert(offsetof(DriverTable, pursued) == 0xa0);
static_assert(offsetof(TargetTable, position) == 0x20);
static_assert(offsetof(TargetTable, velocity) == 0x24);
static_assert(offsetof(TargetTable, searching) == 0x28);
static_assert(offsetof(TargetTable, speed) == 0x2c);
static_assert(offsetof(TargetTable, facing) == 0x34);
static_assert(offsetof(TargetTable, side) == 0x38);
static_assert(offsetof(CameraTable, point) == 0xc);
static_assert(offsetof(CameraTable, velocity) == 0x14);
static_assert(offsetof(CameraTable, remember) == 0x1c);
static_assert(offsetof(CameraTable, destination) == 0x28);
static_assert(offsetof(OwnerTable, body) == 0x54);
static_assert(offsetof(PursuedTable, close) == 0x11c);
static_assert(offsetof(ResolvedTable, resolve) == 0x10);
static_assert(offsetof(CollisionPartyTable, active) == 0x24);
static_assert(offsetof(VoiceTable, event) == 0x90);
static_assert(offsetof(VoiceTable, skid) == 0xf8);
static_assert(offsetof(Collision, kind) == 0x1c);
static_assert(offsetof(Collision, first) == 0x3c);
static_assert(offsetof(Collision, second) == 0x4c);
#endif
}  // namespace nfs::ai::heli
