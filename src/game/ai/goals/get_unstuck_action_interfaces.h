#pragma once
#include "core/original.h"
#include <cstddef>
namespace nfs::ai::unstuck {
using Reply=unsigned NFS_THISCALL(void*);
using SetWord=unsigned NFS_THISCALL(void*,unsigned);
using Object=void* NFS_THISCALL(void*);
using Place=const unsigned* NFS_THISCALL(void*);
struct DriverTable {
    void* unk00[4]; SetWord* recoveryDuration; Reply* occupied;
    void* unk18[3]; Reply* releaseBrake; Reply* drive;
    void* unk2c[3]; SetWord* speed;
    void* unk3c[3]; Reply* ready;
    void* unk4c; SetWord* state;
};
struct GateTable {void* unk00[8]; Reply* reset;};
struct OwnerTable {void* unk00[24]; Place* place;};
struct MeterTable {void* unk00[2]; Object* readings;};
struct __attribute__((may_alias)) Owner {unsigned unk00;void* volatile registry;};
template<class T> const T& TableOf(void* object) {
    return **reinterpret_cast<const T* const volatile*>(object);
}
static_assert(offsetof(DriverTable,recoveryDuration)==0x10);
static_assert(offsetof(DriverTable,occupied)==0x14);
static_assert(offsetof(DriverTable,releaseBrake)==0x24);
static_assert(offsetof(DriverTable,drive)==0x28);
static_assert(offsetof(DriverTable,speed)==0x38);
static_assert(offsetof(DriverTable,ready)==0x48);
static_assert(offsetof(DriverTable,state)==0x50);
static_assert(offsetof(GateTable,reset)==0x20);
static_assert(offsetof(OwnerTable,place)==0x60);
static_assert(offsetof(MeterTable,readings)==8);
}
