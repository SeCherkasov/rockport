#pragma once
#include "core/original.h"
#include "game/math/calculation.h"
#include <cstddef>
namespace nfs::ai::headram {
struct Point { float x,y,z; };
using Object=void* NFS_THISCALL(void*);
using Vector=const float* NFS_THISCALL(void*);
using Fill=void NFS_THISCALL(void*,float*);
using Scalar=math::Calculation NFS_THISCALL(void*);
using Predicate=unsigned NFS_THISCALL(void*);
using SetScalar=void NFS_THISCALL(void*,float);
using SetPoint=void NFS_THISCALL(void*,const float*);
using Command=unsigned NFS_THISCALL(void*,int);
struct VehicleTable {
    void* unknown00[11]; Command* command;
    void* unknown30[2]; SetScalar* speed; SetPoint* destination;
    void* unknown40[3]; Predicate* enabled;
    void* unknown50[5]; Object* target; Predicate* active;
    void* unknown6c[6]; Scalar* stopGate;
};
struct BodyTable {
    void* unknown00[8]; Vector* position; Vector* velocity;
    void* unknown28; Scalar* speed; Scalar* directionSpeed; Fill* facing;
};
struct MoverTable { void* unknown00[21]; Object* body; };
struct OffsetTable { void* unknown00[21]; Vector* offset; void* unknown58[3]; Predicate* blocked; };
struct SpeedTable { void* unknown00[37]; SetScalar* limit; };
struct __attribute__((may_alias)) TargetRecord {
    unsigned char unknown00[0x10]; float position[3]; void* volatile mover;
    float direction[3]; volatile unsigned char obstructed;
};
template<class Table> const Table& TableOf(void* object) {
    return **reinterpret_cast<const Table* const volatile*>(object);
}
static_assert(sizeof(Point)==12);
#if !defined(__x86_64__)
static_assert(offsetof(VehicleTable, command)==0x2c);
static_assert(offsetof(VehicleTable, speed)==0x38);
static_assert(offsetof(VehicleTable, destination)==0x3c);
static_assert(offsetof(VehicleTable, enabled)==0x4c);
static_assert(offsetof(VehicleTable, target)==0x64);
static_assert(offsetof(VehicleTable, active)==0x68);
static_assert(offsetof(VehicleTable, stopGate)==0x84);
static_assert(offsetof(BodyTable, position)==0x20);
static_assert(offsetof(BodyTable, velocity)==0x24);
static_assert(offsetof(BodyTable, speed)==0x2c);
static_assert(offsetof(BodyTable, directionSpeed)==0x30);
static_assert(offsetof(BodyTable, facing)==0x34);
static_assert(offsetof(MoverTable, body)==0x54);
static_assert(offsetof(OffsetTable, offset)==0x54);
static_assert(offsetof(OffsetTable, blocked)==0x64);
static_assert(offsetof(SpeedTable, limit)==0x94);
static_assert(offsetof(TargetRecord, position)==0x10);
static_assert(offsetof(TargetRecord, mover)==0x1c);
static_assert(offsetof(TargetRecord, direction)==0x20);
static_assert(offsetof(TargetRecord, obstructed)==0x2c);
#endif
}
