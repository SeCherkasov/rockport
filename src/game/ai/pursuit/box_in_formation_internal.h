#pragma once

#include "game/ai/pursuit/box_in_formation.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai::box_formation_detail {
using Word __attribute__((may_alias)) = unsigned;

inline float Float(unsigned word) { return __builtin_bit_cast(float, word); }
inline void StoreWord(volatile float& destination, unsigned word) {
    *reinterpret_cast<volatile Word*>(&destination) = word;
}
inline void Round(volatile unsigned& destination, long double value) {
    asm volatile("fstps %0" : "=m"(destination) : "t"(value) : "st", "memory");
}
inline void Round(volatile float& destination, long double value) {
    asm volatile("fstps %0" : "=m"(destination) : "t"(value) : "st", "memory");
}
inline long double Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}

using Object = void* NFS_THISCALL(void*);
using Wide = long double NFS_THISCALL(void*);
struct ProviderTable { void* unk_00[2]; Object* record; };
struct EntryTable { void* unk_00[4]; Object* attributes; };
struct VehicleTable { void* unk_00[23]; Wide* speed; };
struct FormationTable { void* unk_00[4]; Wide* timeToFinisher; };
struct ProviderRecord { unsigned char unk_00[0x1c]; void* volatile holder; };
struct AttributeHolder { void* unk_00; void* volatile entries; };
static_assert(offsetof(VehicleTable, speed) == 0x5c);
static_assert(offsetof(FormationTable, timeToFinisher) == 0x10);
template<class Table> const Table& TableOf(void* object) {
    return **reinterpret_cast<const Table* const volatile*>(object);
}
}  // namespace nfs::ai::box_formation_detail
