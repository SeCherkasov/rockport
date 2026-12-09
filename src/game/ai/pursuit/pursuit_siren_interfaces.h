#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::ai::siren {
// Thiscall queries have no outgoing stack words; only the low byte of
// predicates is meaningful. Registry lookup and flags consume one word.
using Object = void* NFS_THISCALL(void*);
using Predicate = unsigned char NFS_THISCALL(void*);
using Key = unsigned NFS_THISCALL(void*);
using Lookup = void* NFS_THISCALL(void*, unsigned);
using Flags = unsigned char NFS_THISCALL(void*, unsigned);
struct AITable {
    void* unknown00; Object* identity; Object* vehicle;
    void* unknown0c[37]; Object* target;
};
struct IdentityTable { void* unknown00[13]; Key* key; };
struct RegistryTable { void* unknown00[22]; Lookup* volatile owner; };
struct TargetTable {
    void* unknown00[12]; Predicate* speaking;
    void* unknown34[9]; Predicate* answering;
    void* unknown5c[12]; Predicate* distracted;
};
struct VehicleTable {
    void* unknown00[31]; Predicate* fallback;
    void* unknown80[7]; Flags* flags;
};
struct Attributes {
    unsigned unknown00[22]; volatile float quietExtension;
    unsigned unknown5c[2]; volatile float speechRelease;
    unsigned unknown68[5]; volatile float quietDelay;
    unsigned unknown80[9]; volatile unsigned randomRange;
    unsigned unknowna8; volatile float randomOffset;
    unsigned unknownb0[3]; volatile float speechAttack;
};
struct Sound {
    unsigned unknown00[78]; volatile int mode;
    unsigned unknown13c; volatile float distraction;
    unsigned unknown144[5]; volatile int level;
    unsigned unknown15c[14]; volatile int enabled;
    const volatile Attributes* volatile attributes;
};
template<class Table> const Table& TableOf(void* object) {
    return **reinterpret_cast<const Table* const volatile*>(object);
}
static_assert(offsetof(AITable, target) == 0xa0);
static_assert(offsetof(IdentityTable, key) == 0x34);
static_assert(offsetof(RegistryTable, owner) == 0x58);
static_assert(offsetof(TargetTable, speaking) == 0x30);
static_assert(offsetof(TargetTable, answering) == 0x58);
static_assert(offsetof(TargetTable, distracted) == 0x8c);
static_assert(offsetof(VehicleTable, fallback) == 0x7c);
static_assert(offsetof(VehicleTable, flags) == 0x9c);
static_assert(offsetof(Attributes, quietExtension) == 0x58);
static_assert(offsetof(Attributes, speechRelease) == 0x64);
static_assert(offsetof(Attributes, quietDelay) == 0x7c);
static_assert(offsetof(Attributes, randomRange) == 0xa4);
static_assert(offsetof(Attributes, randomOffset) == 0xac);
static_assert(offsetof(Attributes, speechAttack) == 0xbc);
static_assert(offsetof(Sound, mode) == 0x138);
static_assert(offsetof(Sound, distraction) == 0x140);
static_assert(offsetof(Sound, level) == 0x158);
static_assert(offsetof(Sound, enabled) == 0x194);
static_assert(offsetof(Sound, attributes) == 0x198);
}  // namespace nfs::ai::siren
