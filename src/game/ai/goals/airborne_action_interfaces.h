#pragma once
#include <cstddef>
#include "core/original.h"
namespace nfs::ai::airborne {
using Reply=unsigned NFS_THISCALL(void*);
using SetWord=unsigned NFS_THISCALL(void*,unsigned);
struct BodyTable {void* unk00[19];Reply* groundContact;};
struct EligibilityTable {void* unk00[7];Reply* available;};
struct ControlTable {
    void* unk00[5];
    SetWord* neutral14;
    SetWord* neutral18;
    SetWord* neutral1c;
    void* unk20;
    SetWord* neutral24;
    void* unk28;
    SetWord* neutral2c;
};
struct __attribute__((may_alias)) Owner {unsigned unk00;void* volatile registry;};
template<class T> const T& TableOf(void* object) {
    return **reinterpret_cast<const T* const volatile*>(object);
}
static_assert(offsetof(BodyTable,groundContact)==19 * sizeof(void*));
static_assert(offsetof(EligibilityTable,available)==7 * sizeof(void*));
static_assert(offsetof(ControlTable,neutral14)==5 * sizeof(void*));
static_assert(offsetof(ControlTable,neutral18)==6 * sizeof(void*));
static_assert(offsetof(ControlTable,neutral1c)==7 * sizeof(void*));
static_assert(offsetof(ControlTable,neutral24)==9 * sizeof(void*));
static_assert(offsetof(ControlTable,neutral2c)==11 * sizeof(void*));
}
