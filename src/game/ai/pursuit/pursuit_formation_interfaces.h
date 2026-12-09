#pragma once

#include "core/original.h"
#include "game/ai/pursuit/formation_computation.h"
#include "game/ai/pursuit/circle_placement.h"
#include <cstddef>

namespace nfs::ai::formation {
using Object = void* NFS_THISCALL(void*);
using Position = const float* NFS_THISCALL(void*);
using Word = const unsigned* NFS_THISCALL(void*);
using Predicate = unsigned char NFS_THISCALL(void*);
using VehiclePredicate = unsigned char NFS_THISCALL(void*, void*);
using Notify = void NFS_THISCALL(void*);
using Flag = void NFS_THISCALL(void*, int);
using Place = void NFS_THISCALL(void*, const float*, int);
using Goal = void NFS_THISCALL(void*, void*);
using Chase = void NFS_THISCALL(void*, void*, int);
using Wide = long double NFS_THISCALL(void*);
using Step = void NFS_THISCALL(void*, unsigned, void*);

struct PursuitTable {
    void* unknown00[2]; Object* target;
    void* unknown0c[16]; VehiclePredicate* excludes;
};
struct VehicleTable {
    void* unknown00; Object* body;
    void* unknown08[15]; Word* kind;
    void* unknown48[14]; Word* goal;
    void* unknown84[10]; Object* driver;
};
struct BodyTable { void* unknown00[24]; Position* position; };
struct MotionOwnerTable { void* unknown00[21]; Object* motion; };
struct MotionTable {
    void* unknown00[9]; Position* velocity;
    void* unknown28[2]; Wide* speed;
};
struct FormationTable {
    void* unknown00; Step* step; Wide* pace; Wide* duration; Wide* tightening;
};
struct AimTable { void* unknown00[45]; Object* anchor; };
struct SteeringTable { void* unknown00[41]; Place* place; };
struct LevelTable { void* unknown00[4]; Object* attributes; };
struct CopTable {
    void* unknown00[2]; Object* vehicle; Position* position;
    void* unknown10[2]; Chase* chase; Notify* finishFormation;
    void* unknown20[4]; Flag* formationMode; Predicate* inFormation;
    Flag* nearSpot; void* unknown3c[2]; Position* formationPosition;
    Goal* goal; Word* chaseGoal;
    void* unknown50[6]; Predicate* active;
    void* unknown6c[21]; Word* currentGoal;
};
struct SupportTable { void* unknown00[3]; Notify* dismiss; };
template<class Table> const Table& TableOf(void* object) {
    return **reinterpret_cast<const Table* const*>(object);
}
// Only the fields read by these three operations are named.
struct Target {
    unsigned char unknown00[0x10]; float position[3];
    void* volatile motionOwner; float heading[3]; unsigned char active;
};
struct RegistryOwner { void* table; void* volatile registry; };
struct Definition {
    void* table; union { unsigned unknown04; unsigned volatile selectionLimit; };
    unsigned volatile count;
    unsigned char volatile tighteningEnabled; unsigned char unknown0d[7];
    unsigned volatile first; unsigned volatile last;
};
inline void* Registry(void* object) {
    return static_cast<RegistryOwner*>(object)->registry;
}
inline void* MotionOwner(void* target) {
    return static_cast<Target*>(target)->motionOwner;
}
inline const float* TargetPosition(void* target) {
    return static_cast<Target*>(target)->position;
}

// MSVC vector layout: the allocator word is deliberately untouched.
struct ScratchVector {
    unsigned allocator;
    unsigned volatile first, last, capacity;
    void Initialize() { first = 0; last = 0; capacity = 0; }
};
struct CircleArguments {
    void* volatile cops;
    int volatile count;
    float volatile inner;
    float volatile outer;
};
static_assert(sizeof(ScratchVector) == 0x10);
static_assert(sizeof(Spot) == 0x1c);
static_assert(sizeof(CircleRecord) == 0xc);
static_assert(sizeof(CircleArguments) == 0x10);
static_assert(offsetof(Target, active) == 0x2c);
static_assert(offsetof(Definition, first) == 0x14);
static_assert(offsetof(Definition, selectionLimit) == 4);
static_assert(offsetof(PursuitTable, excludes) == 0x4c);
static_assert(offsetof(VehicleTable, kind) == 0x44);
static_assert(offsetof(VehicleTable, goal) == 0x80);
static_assert(offsetof(VehicleTable, driver) == 0xac);
static_assert(offsetof(CopTable, formationMode) == 0x30);
static_assert(offsetof(CopTable, inFormation) == 0x34);
static_assert(offsetof(CopTable, nearSpot) == 0x38);
static_assert(offsetof(CopTable, formationPosition) == 0x44);
static_assert(offsetof(CopTable, goal) == 0x48);
static_assert(offsetof(CopTable, chaseGoal) == 0x4c);
static_assert(offsetof(CopTable, active) == 0x68);
static_assert(offsetof(CopTable, currentGoal) == 0xc0);
static_assert(offsetof(AimTable, anchor) == 0xb4);
static_assert(offsetof(SteeringTable, place) == 0xa4);
static_assert(offsetof(MotionTable, speed) == 0x30);
}  // namespace nfs::ai::formation
