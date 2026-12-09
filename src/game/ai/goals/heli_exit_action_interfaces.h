#pragma once
#include <cstddef>
#include "core/original.h"
namespace nfs::ai::heli_exit {
struct Vector {float x,y,z;};
using Reply=unsigned NFS_THISCALL(void*);
using GetObject=void* NFS_THISCALL(void*);
using GetVector=const Vector* NFS_THISCALL(void*);
using FillVector=unsigned NFS_THISCALL(void*,Vector*);
using SetPoint=unsigned NFS_THISCALL(void*,const Vector*);
using SetWord=unsigned NFS_THISCALL(void*,unsigned);
using Fly=unsigned NFS_THISCALL(void*,Vector);
struct SessionTable {void* unk00;GetObject* owner;};
struct OwnerTable {void* unk00[21];GetObject* body;};
struct BodyTable {
    void* unk00[8];GetVector* position;GetVector* forward;
    void* unk28[3];FillVector* velocity;FillVector* direction;
};
struct PilotTable {
    void* unk00[3];Fly* fly;void* unk10;SetPoint* face;
    void* unk18[5];SetPoint* seedGoal;
};
struct ActorTable {
    void* unk00[11];SetWord* state;void* unk30[2];
    SetWord* speed;SetPoint* goal;
};
struct __attribute__((may_alias)) Owner {unsigned unk00;void* volatile registry;};
template<class T> const T& TableOf(void* object) {
    return **reinterpret_cast<const T* const volatile*>(object);
}
void* PlayerBody();
unsigned FillVelocity(void*,Vector*);
static_assert(sizeof(Vector)==12);
static_assert(offsetof(SessionTable,owner)==4);
static_assert(offsetof(OwnerTable,body)==0x54);
static_assert(offsetof(BodyTable,position)==0x20);
static_assert(offsetof(BodyTable,forward)==0x24);
static_assert(offsetof(BodyTable,velocity)==0x34);
static_assert(offsetof(BodyTable,direction)==0x38);
static_assert(offsetof(PilotTable,fly)==0xc);
static_assert(offsetof(PilotTable,face)==0x14);
static_assert(offsetof(PilotTable,seedGoal)==0x2c);
static_assert(offsetof(ActorTable,state)==0x2c);
static_assert(offsetof(ActorTable,speed)==0x38);
static_assert(offsetof(ActorTable,goal)==0x3c);
}
