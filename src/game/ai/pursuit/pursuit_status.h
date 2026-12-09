#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::ai::pursuit_status {
using WordReply = unsigned NFS_THISCALL(void*);
using ObjectReply = void* NFS_THISCALL(void*);

// Borrowed virtual prefixes only; none describes an allocation size.
struct ControlTable {
    void* unknown00[2];
    ObjectReply* targetRecord;
    WordReply* active;
    void* unknown10[18];
    WordReply* formationGate;
    void* unknown5c[4];
    WordReply* requestFormation;
    void* unknown70[52];
    ObjectReply* levelRecord;
};
struct PlayerTable { void* unknown00[8]; WordReply* isPlayer; };
struct MemberTable { void* unknown00[17]; ObjectReply* type; };
struct RoleTable { void* unknown00[32]; ObjectReply* role; };
struct LevelTable { void* unknown00[4]; ObjectReply* attributes; };
struct __attribute__((may_alias)) TargetRecord {
    unsigned char unknown00[0x1c];
    void* volatile controller;
};
struct __attribute__((may_alias)) TargetState {
    unsigned char unknown00[0x2c];
    unsigned char volatile active;
};
struct __attribute__((may_alias)) RegistryObject {
    unsigned unknown00;
    void* volatile registry;
};
struct __attribute__((may_alias)) LevelValues {
    unsigned char unknown00[0x70];
    unsigned volatile allowance;
    unsigned char unknown74[0x1c];
    unsigned volatile cooldownBits;
    unsigned char unknown94[8];
    unsigned volatile buffer;
};
struct __attribute__((may_alias)) LevelRecord {
    unsigned char unknown00[8];
    LevelValues* volatile values;
};
static_assert(offsetof(ControlTable, targetRecord) == 8);
static_assert(offsetof(ControlTable, active) == 0xc);
static_assert(offsetof(ControlTable, formationGate) == 0x58);
static_assert(offsetof(ControlTable, requestFormation) == 0x6c);
static_assert(offsetof(ControlTable, levelRecord) == 0x140);
static_assert(offsetof(PlayerTable, isPlayer) == 0x20);
static_assert(offsetof(MemberTable, type) == 0x44);
static_assert(offsetof(RoleTable, role) == 0x80);
static_assert(offsetof(LevelTable, attributes) == 0x10);
static_assert(offsetof(TargetRecord, controller) == 0x1c);
static_assert(offsetof(TargetState, active) == 0x2c);
static_assert(offsetof(RegistryObject, registry) == 4);
static_assert(offsetof(LevelRecord, values) == 8);
static_assert(offsetof(LevelValues, allowance) == 0x70);
static_assert(offsetof(LevelValues, cooldownBits) == 0x90);
static_assert(offsetof(LevelValues, buffer) == 0x9c);

template<class Table> const volatile Table& TableOf(void* object) {
    return **reinterpret_cast<const volatile Table* const volatile*>(object);
}
}  // namespace nfs::ai::pursuit_status
