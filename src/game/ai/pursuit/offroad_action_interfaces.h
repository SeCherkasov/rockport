#pragma once
#include <cstddef>
#include "core/original.h"
namespace nfs::ai::offroad_action {
using Object=void* NFS_THISCALL(void*);
using Reply=unsigned NFS_THISCALL(void*);
using Number=long double NFS_THISCALL(void*);
using Word=unsigned NFS_THISCALL(void*,unsigned);
struct ActorTable {
    void* unk00[18];Object* road;void* unk4c;Word* roadMode;
    void* unk54[4];Object* target;void* unk68[7];Number* initialSpeed;
};
struct VehicleTable {void* unk00[36];Number* maximumSpeed;Word* setSpeed;};
struct PursuitTable {void* unk00[25];Reply* unavailable;};
struct BodyTable {void* unk00[8];Object* position;Object* velocity;void* unk28[2];Number* speed;};
struct OwnerTable {void* unk00[21];Object* body;};
struct __attribute__((may_alias)) Owner {unsigned unk00;void* volatile registry;};
struct __attribute__((may_alias)) Target {unsigned char unk00[0x1c];void* volatile owner;unsigned char unk20[0xc];volatile unsigned char inactive;};
template<class Table> const Table& TableOf(void* p) {return **reinterpret_cast<const Table* const volatile*>(p);}
static_assert(offsetof(ActorTable,road)==0x48);
static_assert(offsetof(ActorTable,roadMode)==0x50);
static_assert(offsetof(ActorTable,target)==0x64);
static_assert(offsetof(ActorTable,initialSpeed)==0x84);
static_assert(offsetof(VehicleTable,maximumSpeed)==0x90);
static_assert(offsetof(VehicleTable,setSpeed)==0x94);
static_assert(offsetof(PursuitTable,unavailable)==0x64);
static_assert(offsetof(BodyTable,position)==0x20);
static_assert(offsetof(BodyTable,velocity)==0x24);
static_assert(offsetof(BodyTable,speed)==0x30);
static_assert(offsetof(Target,inactive)==0x2c);
}
