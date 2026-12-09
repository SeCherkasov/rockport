#pragma once
#include <cstddef>
#include "core/original.h"
namespace nfs::ai::jackknife {
using Reply=unsigned NFS_THISCALL(void*);
using Word=unsigned NFS_THISCALL(void*,unsigned);
using Object=void* NFS_THISCALL(void*);
using Point=const unsigned* NFS_THISCALL(void*);
using Fill=void NFS_THISCALL(void*,float*);
using Wide=long double NFS_THISCALL(void*);
struct ActorTable {void* unk00;Object* owner;void* unk08;Point* place;void* unk10[32];Wide* speed;};
struct TargetTable {void* unk00;Object* owner;Word* clear;void* unk0c;Reply* active;};
struct ControlsTable {void* unk00[5];Word* steering;Word* throttle;Word* brake;void* unk20;Word* handbrake;};
struct OwnerTable {void* unk00[21];Object* body;void* unk58[6];Reply* key;};
struct BodyTable {void* unk00[5];Wide* radius;void* unk18[2];Point* place;Point* velocity;void* unk28[3];Fill* facing;};
struct __attribute__((may_alias)) OwnerRecord {unsigned unk00;void* volatile registry;};
template<class T> const T& TableOf(void* p){return **reinterpret_cast<const T* const volatile*>(p);}
inline unsigned LowFalse(unsigned x){return x&0xffffff00u;}
static_assert(offsetof(ActorTable,speed)==0x90);
static_assert(offsetof(TargetTable,active)==0x10);
static_assert(offsetof(ControlsTable,steering)==0x14);
static_assert(offsetof(ControlsTable,handbrake)==0x24);
static_assert(offsetof(OwnerTable,body)==0x54);
static_assert(offsetof(OwnerTable,key)==0x70);
static_assert(offsetof(BodyTable,radius)==0x14);
static_assert(offsetof(BodyTable,place)==0x20);
static_assert(offsetof(BodyTable,velocity)==0x24);
static_assert(offsetof(BodyTable,facing)==0x34);
}
