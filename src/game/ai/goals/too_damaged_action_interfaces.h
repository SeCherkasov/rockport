#pragma once
#include <cstddef>
#include "game/math/calculation.h"
#include "core/original.h"
namespace nfs::ai::too_damaged {
using Reply=unsigned NFS_THISCALL(void*);
using SetWord=unsigned NFS_THISCALL(void*,unsigned);
using GetBody=void* NFS_THISCALL(void*);
using Speed=math::Calculation NFS_THISCALL(void*);
struct ControlTable {
    void* unk00[5];SetWord* neutral14;SetWord* neutral18;SetWord* brake;
    void* unk20;SetWord* neutral24;void* unk28;SetWord* neutral2c;
};
struct DriverTable {void* unk00[30];Reply* disabled;Reply* damaged;};
struct OwnerTable {void* unk00[21];GetBody* body;};
struct BodyTable {void* unk00[12];Speed* speed;};
struct ComponentTable {void* unk00[8];Reply* start;};
struct __attribute__((may_alias)) Owner {unsigned unk00;void* volatile registry;};
struct Slowdown {void* controls;const ControlTable* table;};
template<class T> const T& TableOf(void* object) {
    return **reinterpret_cast<const T* const volatile*>(object);
}
static_assert(offsetof(ControlTable,neutral14)==5 * sizeof(void*));
static_assert(offsetof(ControlTable,neutral18)==6 * sizeof(void*));
static_assert(offsetof(ControlTable,brake)==7 * sizeof(void*));
static_assert(offsetof(ControlTable,neutral24)==9 * sizeof(void*));
static_assert(offsetof(ControlTable,neutral2c)==11 * sizeof(void*));
static_assert(offsetof(DriverTable,disabled)==30 * sizeof(void*));
static_assert(offsetof(DriverTable,damaged)==31 * sizeof(void*));
static_assert(offsetof(OwnerTable,body)==21 * sizeof(void*));
static_assert(offsetof(BodyTable,speed)==12 * sizeof(void*));
static_assert(offsetof(ComponentTable,start)==8 * sizeof(void*));
static_assert(sizeof(Slowdown)==2 * sizeof(void*));
}
