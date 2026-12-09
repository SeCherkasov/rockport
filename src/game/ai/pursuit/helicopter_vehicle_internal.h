#pragma once

#include "game/ai/pursuit/aivehiclehelicopter.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai::helicopter_detail {
using Word __attribute__((may_alias)) = unsigned;
struct __attribute__((may_alias)) Vector { volatile float x, y, z; };
static_assert(sizeof(Vector) == 12);

inline unsigned LoadWord(const volatile float& value) {
    return *reinterpret_cast<const volatile Word*>(&value);
}
inline void StoreWord(volatile float& destination, unsigned word) {
    *reinterpret_cast<volatile Word*>(&destination) = word;
}
inline void CopyVector(Vector& destination, const Vector& source) {
    StoreWord(destination.x, LoadWord(source.x));
    StoreWord(destination.y, LoadWord(source.y));
    StoreWord(destination.z, LoadWord(source.z));
}
inline void Round(volatile float& destination, long double value) {
    asm volatile("fstps %0" : "=m"(destination) : "t"(value) : "st", "memory");
}
inline float Float(unsigned word) { return __builtin_bit_cast(float, word); }
inline const volatile float& Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
inline void PublishTable(unsigned& slot, unsigned table) {
    *reinterpret_cast<volatile Word*>(&slot) = table;
}
inline unsigned short Compare(long double left, const volatile float& right) {
    unsigned short status;
    asm volatile("fcomps %[right]\n\tfnstsw %%ax" : "=a"(status)
        : "t"(left), [right] "m"(right) : "st", "memory");
    return status;
}
inline bool Less(long double left, const volatile float& right) {
    return (Compare(left, right) & 0x4500u) == 0x0100u;
}
inline bool Greater(long double left, const volatile float& right) {
    return (Compare(left, right) & 0x4500u) == 0;
}
inline bool AtMost(long double left, const volatile float& right) {
    const auto status = Compare(left, right) & 0x4500u;
    return status == 0x0100u || status == 0x4000u;
}
inline const float* Coordinates(const Vector& vector) {
    return const_cast<const float*>(&vector.x);
}
inline float* Coordinates(Vector& vector) { return const_cast<float*>(&vector.x); }
template<class T> T* Pointer(unsigned word) { return reinterpret_cast<T*>(word); }
template<class Table> const Table& TableOf(void* object) {
    return **reinterpret_cast<const Table* const volatile*>(object);
}
inline void* PursuitPart(AIVehicleHelicopter& owner) { return &owner.base.field_758; }
inline void* GoalsPart(AIVehicleHelicopter& owner) { return owner.base.base.base.pad_4c; }
inline AIVehicleHelicopter& Owner(void* pursuitPart) {
    return *reinterpret_cast<AIVehicleHelicopter*>(
        reinterpret_cast<unsigned>(pursuitPart) - offsetof(AIVehicleHelicopter, base.field_758));
}
inline void* VehicleHolder(AIVehicleHelicopter& owner) {
    return *reinterpret_cast<void* const volatile*>(&owner.base.base.base.field_34);
}
// SteerToNav reads a distinct borrowed holder word preceding the complete
// owner. No constructor or allocation claim is made for this incoming view.
struct SteeringPrefix { void* volatile holder; unsigned char unk_04[0x14]; };
static_assert(sizeof(SteeringPrefix) == 0x18);
inline void* SteeringHolder(AIVehicleHelicopter& owner) {
    return reinterpret_cast<SteeringPrefix*>(reinterpret_cast<unsigned>(&owner) - 0x18)->holder;
}
struct __attribute__((may_alias)) Target { unsigned char unk_00[0x10]; Vector position; void* volatile object; };
struct __attribute__((may_alias)) RegistryOwner { const void* unk_00; void* volatile registry; };
struct __attribute__((may_alias)) Pursuit { unsigned char unk_00[8]; void* volatile attributes; };
struct __attribute__((may_alias)) SightAttributes { unsigned char unk_00[0x50]; volatile float sightRange; };
struct __attribute__((may_alias)) Navigation {
    unsigned char unk_00[0x50]; volatile unsigned char hasHeading;
    unsigned char unk_51[0x47]; Vector point; unsigned char unk_a4[0x18]; Vector heading;
};
static_assert(offsetof(Target, object) == 0x1c);
static_assert(offsetof(Navigation, point) == 0x98);
static_assert(offsetof(Navigation, heading) == 0xbc);
using Object = void* NFS_THISCALL(void*);
using VectorAddress = const Vector* NFS_THISCALL(void*);
using FillVector = void NFS_THISCALL(void*, float*);
using SetVector = void NFS_THISCALL(void*, const float*);
using SetWord = void NFS_THISCALL(void*, unsigned);
using Wide = long double NFS_THISCALL(void*);
using Count = unsigned NFS_THISCALL(void*);
using Flag = unsigned char NFS_THISCALL(void*);
using HasGoal = unsigned char NFS_THISCALL(void*, const volatile unsigned*);
struct __attribute__((may_alias)) VehicleTable {
    void* unk_00[14]; SetWord* speed; SetVector* target;
    void* unk_40[2]; Object* navigator; void* unk_4c;
    SetWord* pathMode; Object* body;
};
struct __attribute__((may_alias)) PursuitTable {
    void* unk_00[3]; void NFS_THISCALL (*point)(void*, unsigned, unsigned, unsigned);
    void* unk_10; SetVector* steer;
};
struct __attribute__((may_alias)) GoalsTable { void* unk_00[40]; Count* pursuitCount; void* unk_a4[6]; HasGoal* hasGoal; };
struct __attribute__((may_alias)) PerpetratorTable { void* unk_00[4]; Object* pursuit; void* unk_14[7]; Flag* hidden; };
struct __attribute__((may_alias)) BodyTable {
    void* unk_00[8]; VectorAddress* position; VectorAddress* velocity;
    void* unk_28; Wide* speed; void* unk_30; FillVector* forward;
    void* unk_38[10]; SetVector* setVelocity;
};
struct __attribute__((may_alias)) HelicopterTable { void* unk_00[10]; void NFS_THISCALL (*notifyCeiling)(void*, float*); };
static_assert(offsetof(PursuitTable, point) == 0x0c);
static_assert(offsetof(PursuitTable, steer) == 0x14);
static_assert(offsetof(BodyTable, position) == 0x20);
static_assert(offsetof(BodyTable, velocity) == 0x24);
static_assert(offsetof(BodyTable, speed) == 0x2c);
static_assert(offsetof(BodyTable, forward) == 0x34);
static_assert(offsetof(VehicleTable, target) == 0x3c);
static_assert(offsetof(VehicleTable, pathMode) == 0x50);
static_assert(offsetof(VehicleTable, body) == 0x54);
static_assert(offsetof(GoalsTable, pursuitCount) == 0xa0);
static_assert(offsetof(GoalsTable, hasGoal) == 0xbc);
static_assert(offsetof(PerpetratorTable, hidden) == 0x30);
static_assert(offsetof(BodyTable, setVelocity) == 0x60);
static_assert(offsetof(HelicopterTable, notifyCeiling) == 0x28);
}

namespace nfs::math {
long double UMath_Normalize(float*);
long double SquaredDistance_401930(const float*, const float*);
long double LengthOf_410180(const float*);
float AbsoluteValue(float);
float* NormaliseIntoGated(const float*, float*);
void UMath_ScaleAdd(const float*, float, const float*, float*);
long double NFS_THISCALL HeliSheetCoordinate_GetElevation(void*, const float*, float*, unsigned char*);
}
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
void* NFS_THISCALL SortedRemoveValue8(void*, const void*);
}
namespace nfs::world {
int AmIinATunnel(const void*, int);
void* NFS_THISCALL Construct_4048c0(void*);
}
