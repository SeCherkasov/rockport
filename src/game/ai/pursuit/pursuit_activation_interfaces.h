#pragma once

#include "game/ai/pursuit/cop_car_interfaces.h"

namespace nfs::ai::activation {
using Enable = void NFS_THISCALL(void*, unsigned);
struct StateTable {
    void* unk_00[17];
    copcar::Object* activeName;
    void* unk_48[22];
    Enable* enable;
};
struct PursuitTable { void* unk_00[4]; Enable* enable; };
struct PositionTable { void* unk_00; copcar::Vector* position; };
struct NamedState { volatile unsigned key; };

template<class T> const volatile T* Table(void* object) {
    return *reinterpret_cast<const volatile T* const volatile*>(object);
}
static_assert(offsetof(StateTable, activeName) == 0x44);
static_assert(offsetof(StateTable, enable) == 0xa0);
static_assert(offsetof(PursuitTable, enable) == 0x10);
static_assert(offsetof(PositionTable, position) == 4);
} // namespace nfs::ai::activation
