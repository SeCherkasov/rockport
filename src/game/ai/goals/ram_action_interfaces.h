#pragma once
#include "core/original.h"
#include "game/math/calculation.h"
#include <cstddef>
namespace nfs::ai::ram {
struct Point { float x,y,z; };
using Object=void* NFS_THISCALL(void*);
using Predicate=unsigned NFS_THISCALL(void*);
using Vector=const float* NFS_THISCALL(void*);
using Fill=void NFS_THISCALL(void*,float*);
using WideScalar=math::Calculation NFS_THISCALL(void*);
using SetWord=unsigned NFS_THISCALL(void*,unsigned);
using SetPoint=unsigned NFS_THISCALL(void*,const float*);
struct VehicleTable {
    void* unknown00[11]; SetWord* command;
    void* unknown30[2]; SetWord* speed; SetPoint* destination;
    void* unknown40[3]; Predicate* enabled;
    void* unknown50[5]; Object* target; Predicate* active; Object* ring;
    void* unknown70[5]; WideScalar* stopGate;
    void* unknown88[3]; Object* attributes;
    void* unknown98[2]; Object* driver;
    void* unknowna4[7]; Object* goal;
};
struct BodyTable {
    void* unknown00[8]; Vector* position; Vector* velocity;
    void* unknown28; WideScalar* speed; WideScalar* directionSpeed; Fill* facing;
};
struct DriverTable {
    void* unknown00[2]; Object* vehicle;
    void* unknown0c[70]; Predicate* boosted;
};
struct PullAttributeTable { void* unknown00[4]; Object* instance; };
struct ControlsTable {
    void* unknown00[5]; SetWord* release;
    SetWord* throttle; SetWord* brake; SetWord* steer;
    SetWord* handbrake; void* unknown28; SetWord* gear;
};
struct __attribute__((may_alias)) RegistryOwner {
    unsigned unknown00; void* volatile registry;
};
struct __attribute__((may_alias)) AttributeView {
    unsigned unknown00[2]; const void* volatile collection;
};
struct MoverTable { void* unknown00[21]; Object* body; };
struct OffsetTable { void* unknown00[21]; Vector* offset; };
struct SpeedTable { void* unknown00[36]; WideScalar* current; SetWord* limit; };
struct __attribute__((may_alias)) TargetRecord {
    unsigned char unknown00[0x10]; float position[3]; void* volatile mover;
    float direction[3]; volatile unsigned char obstructed;
};
template<class Table> const Table& TableOf(void* object) {
    return **reinterpret_cast<const Table* const volatile*>(object);
}
static_assert(sizeof(Point)==12);
#if !defined(__x86_64__)
static_assert(offsetof(DriverTable,vehicle)==8);
static_assert(offsetof(DriverTable,boosted)==0x124);
static_assert(offsetof(PullAttributeTable,instance)==0x10);
static_assert(offsetof(ControlsTable,release)==0x14);
static_assert(offsetof(ControlsTable,throttle)==0x18);
static_assert(offsetof(ControlsTable,brake)==0x1c);
static_assert(offsetof(ControlsTable,steer)==0x20);
static_assert(offsetof(ControlsTable,handbrake)==0x24);
static_assert(offsetof(ControlsTable,gear)==0x2c);
static_assert(offsetof(RegistryOwner,registry)==4);
static_assert(offsetof(AttributeView,collection)==8);
static_assert(offsetof(VehicleTable,command)==0x2c);
static_assert(offsetof(VehicleTable,speed)==0x38);
static_assert(offsetof(VehicleTable,destination)==0x3c);
static_assert(offsetof(VehicleTable,enabled)==0x4c);
static_assert(offsetof(VehicleTable,target)==0x64);
static_assert(offsetof(VehicleTable,active)==0x68);
static_assert(offsetof(VehicleTable,ring)==0x6c);
static_assert(offsetof(VehicleTable,stopGate)==0x84);
static_assert(offsetof(VehicleTable,attributes)==0x94);
static_assert(offsetof(VehicleTable,driver)==0xa0);
static_assert(offsetof(VehicleTable,goal)==0xc0);
static_assert(offsetof(BodyTable,position)==0x20);
static_assert(offsetof(BodyTable,velocity)==0x24);
static_assert(offsetof(BodyTable,speed)==0x2c);
static_assert(offsetof(BodyTable,directionSpeed)==0x30);
static_assert(offsetof(BodyTable,facing)==0x34);
static_assert(offsetof(MoverTable,body)==0x54);
static_assert(offsetof(OffsetTable,offset)==0x54);
static_assert(offsetof(SpeedTable,current)==0x90);
static_assert(offsetof(SpeedTable,limit)==0x94);
static_assert(offsetof(TargetRecord,position)==0x10);
static_assert(offsetof(TargetRecord,mover)==0x1c);
static_assert(offsetof(TargetRecord,direction)==0x20);
static_assert(offsetof(TargetRecord,obstructed)==0x2c);
#endif
}
