#pragma once

#include "core/original.h"
#include "game/math/calculation.h"
#include <cstddef>

namespace nfs::ai::offroad {
using Object = void* NFS_THISCALL(void*);
using Vector = const float* NFS_THISCALL(void*);
using Fill = void NFS_THISCALL(void*, float*);
using Number = math::Calculation NFS_THISCALL(void*);
using Acceleration = math::Calculation NFS_THISCALL(void*, unsigned);
using Predicate = unsigned char NFS_THISCALL(void*);
using Notify = void NFS_THISCALL(void*);
using SetWord = void NFS_THISCALL(void*, unsigned);
using SetVector = void NFS_THISCALL(void*, const float*);
struct VehicleAITab {
    void* unknown00[11]; SetWord* mode; Notify* useNos;
    void* unknown34; SetWord* desiredSpeed; SetVector* destination;
    void* unknown40[2]; Object* road; void* unknown4c; SetWord* roadMode;
    void* unknown54[4]; Object* target; void* unknown68; Object* neighbours;
    void* unknown70; Number* maximumSpeed; Acceleration* acceleration;
    void* unknown7c[6]; Object* attributes;
    void* unknown98[2]; Object* pursuit;
    void* unknowna4[4]; Object* currentRoad; Object* futureRoad;
};
struct BodyTab {
    void* unknown00[8]; Vector* position; Vector* velocity;
    void* unknown28[2]; Number* speed; Fill* forward;
};
struct VehicleTab { void* unknown00[36]; Number* speed; };
struct MotionOwnerTab { void* unknown00[21]; Object* motion; };
struct PursuitTab {
    void* unknown00[2]; Object* target;
    void* unknown0c[14]; Vector* formationOffset;
    void* unknown48[55]; Predicate* jerk;
};
struct InputTab { void* unknown00[2]; Object* controls; void* unknown0c[5]; SetWord* nos; };
struct EngineTab { void* unknown00[8]; Predicate* nos; };
struct PerpetratorTab {
    void* unknown00; Number* heat; void* unknown08[2]; Object* attributes;
    void* unknown14[4]; Predicate* racing;
};
template<class Table> const Table& TableOf(void* self) {
    return **reinterpret_cast<const Table* const*>(self);
}
struct Target {
    unsigned char unknown00[0x10]; float position[3];
    void* volatile motionOwner; float heading[3];
};
struct RegistryOwner { void* table; void* volatile registry; };
struct AttributeValues {
    unsigned char unknown00[8]; float* volatile values;
};
struct Controls { unsigned char unknown00[0x21]; unsigned char volatile nos; };
struct RoadEdges {
    unsigned char unknown00[0xc]; float nearPoint[2], farPoint[2], heading[2];
};
struct Road {
    unsigned char unknown00[0x50]; unsigned char volatile valid, racing;
    unsigned char unknown52[3]; unsigned char volatile occluded;
    unsigned char unknown56[2]; unsigned volatile occlusionFirst, occlusionLast;
    unsigned char unknown60[0x18]; unsigned volatile state;
    unsigned unknown7c; unsigned volatile mode;
    unsigned char unknown84[0x14]; float position[3];
    unsigned char unknowna4[0x18]; float direction[3];
    unsigned char unknownc8[0x9c]; float occludedPosition[3];
    unsigned char unknown170[0x154]; float lane;
};
inline void* Registry(void* self) { return static_cast<RegistryOwner*>(self)->registry; }
inline math::Calculation Wide(float value) { return value; }
inline float Round(math::Calculation value) { volatile float cell = value; return cell; }
inline unsigned RawWord(const volatile void* cell) {
    return *static_cast<const volatile unsigned*>(cell);
}
inline void CopyVector(float* out, const void* from) {
    const auto* words = static_cast<const volatile unsigned*>(from);
    for (unsigned i = 0; i < 3; ++i) {
        const unsigned word = words[i];
        __builtin_memcpy(out + i, &word, sizeof word);
    }
}
#if !defined(__x86_64__)
static_assert(offsetof(VehicleAITab, attributes) == 0x94);
static_assert(offsetof(VehicleAITab, currentRoad) == 0xb4);
static_assert(offsetof(PursuitTab, formationOffset) == 0x44);
static_assert(offsetof(PursuitTab, jerk) == 0x124);
static_assert(offsetof(PerpetratorTab, racing) == 0x24);
#endif
static_assert(offsetof(Road, position) == 0x98);
static_assert(offsetof(Road, direction) == 0xbc);
static_assert(offsetof(Road, occludedPosition) == 0x164);
static_assert(offsetof(Road, lane) == 0x2c4);
}  // namespace nfs::ai::offroad
