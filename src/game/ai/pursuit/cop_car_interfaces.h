#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::ai::copcar {
using Object = void* NFS_THISCALL(void*);
using Number = long double NFS_THISCALL(void*);
using Predicate = unsigned char NFS_THISCALL(void*);
using Notify = void NFS_THISCALL(void*);
using Fill = void NFS_THISCALL(void*, float*);
using Vector = const float* NFS_THISCALL(void*);
using Kind = int NFS_THISCALL(void*);
using Step = void NFS_THISCALL(void*, unsigned);
using Accept = unsigned char NFS_THISCALL(void*, void*);
using Place = unsigned char NFS_THISCALL(void*, const float*, const float*);
struct VehicleAITable {
    void* unknown00; Object* owner; Object* state;
    void* unknown0c[22]; Object* target;
    void* unknown68[12]; Notify* leaveGround; Notify* enterGround; Object* gate;
};
struct PursuitTable {
    void* unknown00[5]; Predicate* active;
    void* unknown18[25]; Accept* accept;
};
struct BodyTable {
    void* unknown00[8]; Vector* position;
    void* unknown24[3]; Number* speed; Fill* forward;
};
struct OwnerTable { void* unknown00[21]; Object* body; };
struct StateTable {
    void* unknown00[14]; Kind* kind;
    void* unknown3c[11]; Place* place;
    void* unknown6c[22]; Predicate* grounded;
};
struct PerpetratorTable {
    void* unknown00; Number* heat; void* unknown08[2]; Object* attributes;
    void* unknown14[6]; Predicate* seen;
    void* unknown30[9]; Number* lastOffence;
    void* unknown58; Number* wanted;
};
struct MarkerTable { void* unknown00[40]; Object* marker; };
struct GateTable { void* unknown00[25]; Predicate* visible; };
struct WorldTable { void* unknown00[9]; Predicate* running; };
struct VehicleTable { void* unknown00; Object* subject; void* unknown08[20]; Kind* kind;
    void* unknown5c[13]; Number* speed; };
struct RootTable { void* unknown00[20]; Step* update; };
struct AttachedTable { void* unknown00[2]; Step* update; };
struct CollisionBodyTable { void* unknown00; Vector* position; };
struct RegistryOwner { void* table; void* volatile registry; };
struct AttributeObject { unsigned unknown00[2]; const float* volatile values; };
template<class Table> const Table& TableOf(void* self) {
    return **reinterpret_cast<const Table* const volatile*>(self);
}
inline unsigned RawWord(const volatile void* cell) {
    return *static_cast<const volatile unsigned*>(cell);
}
inline void CopyPoint(float* out, const void* input) {
    const auto* source = static_cast<const volatile unsigned*>(input);
    for (unsigned i = 0; i < 3; ++i) {
        const unsigned word = source[i];
        __builtin_memcpy(out + i, &word, 4);
    }
}
inline float Round(long double value) { volatile float word = value; return word; }
inline long double Wide(float value) { return value; }
static_assert(offsetof(VehicleAITable, target) == 0x64);
static_assert(offsetof(VehicleAITable, leaveGround) == 0x98);
static_assert(offsetof(VehicleAITable, gate) == 0xa0);
static_assert(offsetof(PursuitTable, accept) == 0x7c);
static_assert(offsetof(StateTable, kind) == 0x38);
static_assert(offsetof(StateTable, place) == 0x68);
static_assert(offsetof(StateTable, grounded) == 0xc4);
static_assert(offsetof(PerpetratorTable, seen) == 0x2c);
static_assert(offsetof(PerpetratorTable, lastOffence) == 0x54);
static_assert(offsetof(PerpetratorTable, wanted) == 0x5c);
static_assert(offsetof(VehicleTable, kind) == 0x58);
static_assert(offsetof(VehicleTable, speed) == 0x90);
}  // namespace nfs::ai::copcar
