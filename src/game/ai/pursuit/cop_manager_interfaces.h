#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::ai::cop {
// Borrowed interfaces at the manager's native call sites. They express the
// observed argument/return contract without owning the external objects.
using Object = void* NFS_THISCALL(void*);
using Vector = const float* NFS_THISCALL(void*);
using Handle = unsigned NFS_THISCALL(void*);
using Key = const unsigned* NFS_THISCALL(void*);
using Name = const char* NFS_THISCALL(void*);
using Predicate = bool NFS_THISCALL(void*);
using Notify = void NFS_THISCALL(void*);
using Integer = int NFS_THISCALL(void*);
using Attach = void NFS_THISCALL(void*, void*);
using Fill = void NFS_THISCALL(void*, float*);
using Wide = long double NFS_THISCALL(void*);
using Word = void NFS_THISCALL(void*, unsigned);
using Place = bool NFS_THISCALL(void*, const float*, const float*);
using RoadPlace = void NFS_THISCALL(void*, unsigned, unsigned, unsigned);
using NavPlace = bool NFS_THISCALL(void*, void*);
using Target = void NFS_THISCALL(void*, unsigned, void*);
using Gate = unsigned char NFS_THISCALL(void*, unsigned);

struct VehicleTable {
    void* unk_0[1];
    Object* owner;
    void* unk_8[1];
    Vector* position;
    void* unk_10[9];
    Handle* handle;
    void* unk_38[3];
    Key* key;
    void* unk_48[1];
    Name* name;
    void* unk_50[3];
    Predicate* busy;
    void* unk_60[2];
    Place* place;
    void* unk_6c[4];
    Predicate* out;
    Notify* reset;
    void* unk_84[1];
    Predicate* active;
    void* unk_8c[8];
    Object* ai;
};
static_assert(offsetof(VehicleTable, owner) == 0x4);
static_assert(offsetof(VehicleTable, position) == 0xc);
static_assert(offsetof(VehicleTable, handle) == 0x34);
static_assert(offsetof(VehicleTable, key) == 0x44);
static_assert(offsetof(VehicleTable, name) == 0x4c);
static_assert(offsetof(VehicleTable, busy) == 0x5c);
static_assert(offsetof(VehicleTable, place) == 0x68);
static_assert(offsetof(VehicleTable, out) == 0x7c);
static_assert(offsetof(VehicleTable, reset) == 0x80);
static_assert(offsetof(VehicleTable, active) == 0x88);
static_assert(offsetof(VehicleTable, ai) == 0xac);

// The retirement paths test AL/nonzero, rather than a canonical C++ bool.
using RetiringFlag = unsigned char NFS_THISCALL(void*);
struct RetiringVehicleTable { void* unk_0[34]; RetiringFlag* active; };
struct RestartOwnerTable { void* unk_0[13]; Object* unspawnTarget; };
struct RestartClientTable { void* unk_0[2]; Notify* release; };
static_assert(offsetof(RetiringVehicleTable, active) == 0x88);
static_assert(offsetof(RestartOwnerTable, unspawnTarget) == 0x34);
static_assert(offsetof(RestartClientTable, release) == 8);

struct VehicleAITable {
    void* unk_0[21];
    RoadPlace* placeOnRoad;
    NavPlace* placeAtNavigator;
    Place* placeAtPoint;
    void* unk_60[10];
    Notify* activate;
    Notify* reset;
    void* unk_90[2];
    Notify* recover;
    void* unk_9c[1];
    Object* target;
    Object* pursuit;
};
static_assert(offsetof(VehicleAITable, placeOnRoad) == 0x54);
static_assert(offsetof(VehicleAITable, placeAtNavigator) == 0x58);
static_assert(offsetof(VehicleAITable, placeAtPoint) == 0x5c);
static_assert(offsetof(VehicleAITable, activate) == 0x88);
static_assert(offsetof(VehicleAITable, reset) == 0x8c);
static_assert(offsetof(VehicleAITable, recover) == 0x98);
static_assert(offsetof(VehicleAITable, target) == 0xa0);
static_assert(offsetof(VehicleAITable, pursuit) == 0xa4);

struct PursuitTable {
    void* unk_0[2];
    Object* target;
    Attach* remove;
    void* unk_10[26];
    Attach* attach;
    Attach* detach;
    void* unk_80[37];
    Integer* kind;
    void* unk_118[8];
    Notify* heatChanged;
};
static_assert(offsetof(PursuitTable, target) == 0x8);
static_assert(offsetof(PursuitTable, remove) == 0xc);
static_assert(offsetof(PursuitTable, attach) == 0x78);
static_assert(offsetof(PursuitTable, detach) == 0x7c);
static_assert(offsetof(PursuitTable, kind) == 0x114);
static_assert(offsetof(PursuitTable, heatChanged) == 0x138);

struct PursuitAITable {
    void* unk_0[1];
    Notify* patrol;
    Notify* roadblock;
    void* unk_c[3];
    Target* setTarget;
    void* unk_1c[23];
    Notify* spawned;
    void* unk_7c[1];
    Key* targetKey;
};
static_assert(offsetof(PursuitAITable, patrol) == 0x4);
static_assert(offsetof(PursuitAITable, roadblock) == 0x8);
static_assert(offsetof(PursuitAITable, setTarget) == 0x18);
static_assert(offsetof(PursuitAITable, spawned) == 0x78);
static_assert(offsetof(PursuitAITable, targetKey) == 0x80);

struct PhysicsTable {
    void* unk_0[5];
    Wide* radius;
    void* unk_18[2];
    Vector* position;
    Vector* direction;
    void* unk_28[3];
    Fill* fillDirection;
};
static_assert(offsetof(PhysicsTable, radius) == 0x14);
static_assert(offsetof(PhysicsTable, position) == 0x20);
static_assert(offsetof(PhysicsTable, direction) == 0x24);
static_assert(offsetof(PhysicsTable, fillDirection) == 0x34);

struct ObjectTable {
    void* unk_0[1];
    Object* object;
    void* unk_8[19];
    Object* body;
};
static_assert(offsetof(ObjectTable, object) == 0x4);
static_assert(offsetof(ObjectTable, body) == 0x54);

struct PerpTable {
    void* unk_0[1];
    Wide* heat;
    Word* setHeat;
};
static_assert(offsetof(PerpTable, heat) == 0x4);
static_assert(offsetof(PerpTable, setHeat) == 0x8);

struct DriverTable {
    void* unk_0[40];
    Object* pursuit;
    void* unk_a4[1];
    Vector* position;
    void* unk_ac[2];
    Object* road;
};
static_assert(offsetof(DriverTable, pursuit) == 0xa0);
static_assert(offsetof(DriverTable, position) == 0xa8);
static_assert(offsetof(DriverTable, road) == 0xb4);

struct GateTable {
    void* unk_0[1];
    Gate* enabled;
    void* unk_8[6];
    Predicate* blocked;
};
static_assert(offsetof(GateTable, enabled) == 0x4);
static_assert(offsetof(GateTable, blocked) == 0x20);

struct AdoptTable {
    void* unk_0[2];
    Attach* adopt;
};
static_assert(offsetof(AdoptTable, adopt) == 0x8);

struct SinkTable {
    void* unk_0[1];
    Attach* adopt;
};
static_assert(offsetof(SinkTable, adopt) == 0x4);

struct BreakerTable {
    void* unk_0[7];
    Notify* stop;
};
static_assert(offsetof(BreakerTable, stop) == 0x1c);

struct SteeringTable {
    void* unk_0[13];
    Fill* fillDirection;
};
static_assert(offsetof(SteeringTable, fillDirection) == 0x34);

template<class Table> const Table& TableOf(void* object) {
    return **reinterpret_cast<Table**>(object);
}
using Release = void NFS_THISCALL(void*, void*, unsigned);
struct CacheTable { void* unk_0[2]; Release* release; };
static_assert(offsetof(CacheTable, release) == 8);
struct OwnedTable { void* unk_0; Notify* destroy; };
static_assert(offsetof(OwnedTable, destroy) == 4);
struct Interfaces { void* table; void* interfaces; };
inline void* Registry(void* object) { return static_cast<Interfaces*>(object)->interfaces; }
struct Factory { unsigned key; void* create; Factory* next; };
// Native factory calls reserve four words and write only the first three.
// The fourth caller cell remains live (0x43cccf/0x42ed01).
__attribute__((noinline)) inline void* CreateWithContext(void* entry, const unsigned* words) {
    void* result;
    asm volatile("subl $16, %%esp\n\t"
                 "movl 0(%[words]), %%ecx\n\t"
                 "movl %%ecx, 0(%%esp)\n\t"
                 "movl 4(%[words]), %%edx\n\t"
                 "movl %%edx, 4(%%esp)\n\t"
                 "movl 8(%[words]), %%ecx\n\t"
                 "movl %%ecx, 8(%%esp)\n\t"
                 "call *%[entry]\n\t"
                 "addl $16, %%esp"
                 : "=a"(result) : [entry] "r"(entry), [words] "r"(words)
                 : "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
inline void* CreateWithEmptyContext(void* entry) {
    const unsigned words[3] = {0, 0, 0};
    return CreateWithContext(entry, words);
}
struct VehicleCreationRequest {
    unsigned type;
    unsigned key;
    void* context;
    unsigned unk_c;
    unsigned kind;
    unsigned model;
    const float* toward;
    const float* at;
    unsigned flags;
    void* owner;
    unsigned first;
    unsigned second;
};
static_assert(sizeof(VehicleCreationRequest) == 0x30);
static_assert(offsetof(VehicleCreationRequest, owner) == 0x24);
struct SpawnRequest {
    unsigned at[3];
    unsigned toward[3];
    char name[32];
    unsigned char pursue;
    unsigned char roadblock;
    unsigned char unk_3a[2];
};
static_assert(sizeof(SpawnRequest) == 0x3c);
struct Links { Links* next; Links* prev; };
struct SpawnNode { Links links; SpawnRequest request; };
struct Zone { unsigned centre[3]; float deadline; float radius; };
struct ZoneNode { Links links; Zone zone; };
static_assert(sizeof(SpawnNode) == 0x44);
static_assert(sizeof(ZoneNode) == 0x1c);

// Borrowed tables used by the three manager update phases (4314c0,
// 43e8d0,439ee0). Distinct interfaces keep unlike returns at the same slot
// separate; none of these views owns the object behind it.
// These call sites test AL for nonzero; no bool normalization is assumed.
using UpdateFlag = unsigned char NFS_THISCALL(void*);
struct UpdateVehicleTable {
    void* unk_0[17]; Key* key; void* unk_48[13]; UpdateFlag* out;
    void* unk_80[2]; UpdateFlag* active; void* unk_8c[8]; Object* ai;
};
static_assert(offsetof(UpdateVehicleTable, key) == 0x44);
static_assert(offsetof(UpdateVehicleTable, out) == 0x7c);
static_assert(offsetof(UpdateVehicleTable, active) == 0x88);
static_assert(offsetof(UpdateVehicleTable, ai) == 0xac);
using Accept = unsigned char NFS_THISCALL(void*, void*);
using SpikeCount = short NFS_THISCALL(void*);
struct PatrolVehicleTable {
    void* unk_0; Object* body; void* unk_8[15]; Key* key;
    void* unk_48[6]; Wide* speed; void* unk_64[6]; UpdateFlag* held;
    void* unk_80[2]; UpdateFlag* active; void* unk_8c[8]; Object* ai;
    void* unk_b0[5]; UpdateFlag* kept;
};
static_assert(offsetof(PatrolVehicleTable, key)==0x44);
static_assert(offsetof(PatrolVehicleTable, speed)==0x60);
static_assert(offsetof(PatrolVehicleTable, held)==0x7c);
static_assert(offsetof(PatrolVehicleTable, active)==0x88);
static_assert(offsetof(PatrolVehicleTable, ai)==0xac);
static_assert(offsetof(PatrolVehicleTable, kept)==0xc4);
struct PatrolBodyTable {
    void* unk_0[13]; Handle* handle; void* unk_38[10]; Key* position;
};
static_assert(offsetof(PatrolBodyTable, position)==0x60);
struct PatrolAITable {
    void* unk_0[36]; Gate* occupied; void* unk_94[3]; Object* pursuit;
    void* unk_a4[7]; Key* goalKind;
};
static_assert(offsetof(PatrolAITable, occupied)==0x90);
static_assert(offsetof(PatrolAITable, pursuit)==0xa0);
static_assert(offsetof(PatrolAITable, goalKind)==0xc0);
struct PursuitSubjectTable { void* unk_0[2]; Object* subject; };
static_assert(offsetof(PursuitSubjectTable, subject)==8);
struct SubjectView {
    void* table; unsigned unk_4[3]; unsigned position[3]; void* vehicle;
    unsigned direction[3]; unsigned char flag; unsigned char unk_2d[3];
};
static_assert(offsetof(SubjectView, position)==0x10);
static_assert(offsetof(SubjectView, vehicle)==0x1c);
static_assert(offsetof(SubjectView, direction)==0x20);
static_assert(offsetof(SubjectView, flag)==0x2c);
struct PatrolRiderTable { void* unk_0[21]; Object* mover; };
static_assert(offsetof(PatrolRiderTable, mover)==0x54);
struct PatrolMoverTable {
    void* unk_0[9]; Key* direction; void* unk_28[2]; Wide* speed;
};
static_assert(offsetof(PatrolMoverTable, direction)==0x24);
static_assert(offsetof(PatrolMoverTable, speed)==0x30);
struct DriverGoalTable { void* unk_0[11]; Object* pursuit; };
static_assert(offsetof(DriverGoalTable, pursuit)==0x2c);
struct PursuitBoardTable {
    void* unk_0[2]; Attach* adopt; Attach* detach;
};
static_assert(offsetof(PursuitBoardTable, adopt)==8);
static_assert(offsetof(PursuitBoardTable, detach)==0xc);
struct PursuitSeatTable { void* unk_0; Attach* attach; Attach* detach; };
static_assert(offsetof(PursuitSeatTable, attach)==4);
static_assert(offsetof(PursuitSeatTable, detach)==8);
struct PursuitBusTable { void* unk_0[4]; Attach* finished; };
static_assert(offsetof(PursuitBusTable, finished)==0x10);
struct ManagedPursuitTable {
    void* unk_0; Accept* accepts; Object* subject; Attach* remove;
    void* unk_10[11]; Integer* requestState; void* unk_40[4]; Name* vehicleName;
    void* unk_54[7]; UpdateFlag* finished; UpdateFlag* primary;
    Attach* attach; Attach* detach; void* unk_80; Integer* priority;
    void* unk_88[5]; Attach* removeUnit;
};
static_assert(offsetof(ManagedPursuitTable, requestState)==0x3c);
static_assert(offsetof(ManagedPursuitTable, vehicleName)==0x50);
static_assert(offsetof(ManagedPursuitTable, finished)==0x70);
static_assert(offsetof(ManagedPursuitTable, primary)==0x74);
static_assert(offsetof(ManagedPursuitTable, attach)==0x78);
static_assert(offsetof(ManagedPursuitTable, detach)==0x7c);
static_assert(offsetof(ManagedPursuitTable, priority)==0x84);
static_assert(offsetof(ManagedPursuitTable, removeUnit)==0x9c);
struct RoadblockTable {
    void* unk_0[4]; Notify* finish; Integer* units; void* unk_18;
    Object* owner; Word* dodge; UpdateFlag* dodged; void* unk_28[4];
    Vector* position; Vector* direction; void* unk_40[2]; SpikeCount* spikes;
};
static_assert(offsetof(RoadblockTable, finish)==0x10);
static_assert(offsetof(RoadblockTable, units)==0x14);
static_assert(offsetof(RoadblockTable, owner)==0x1c);
static_assert(offsetof(RoadblockTable, dodge)==0x20);
static_assert(offsetof(RoadblockTable, dodged)==0x24);
static_assert(offsetof(RoadblockTable, position)==0x38);
static_assert(offsetof(RoadblockTable, direction)==0x3c);
static_assert(offsetof(RoadblockTable, spikes)==0x48);
struct RoadblockOwnerTable {
    void* unk_0[2]; Object* subject; void* unk_c[55]; Notify* dodged;
    void* unk_ec[4]; Word* spikesDodged;
};
static_assert(offsetof(RoadblockOwnerTable, dodged)==0xe8);
static_assert(offsetof(RoadblockOwnerTable, spikesDodged)==0xfc);
struct PursuitVehicleAITable {
    void* unk_0[40]; Object* ownerPursuit; Object* roadblock;
};
static_assert(offsetof(PursuitVehicleAITable, ownerPursuit) == 0xa0);
static_assert(offsetof(PursuitVehicleAITable, roadblock) == 0xa4);
struct UpdateReleaseTable { void* unk_0; Notify* release; void* unk_8; Notify* reset; };
static_assert(offsetof(UpdateReleaseTable, release) == 4);
static_assert(offsetof(UpdateReleaseTable, reset) == 0xc);
struct UnitNode { Links links; void* unit; };
static_assert(sizeof(UnitNode)==0xc);
// Borrowed support request and vector prefix used by 41f130/41f480/41f2e0/41f650.
struct __attribute__((may_alias)) SupportRequest {
    int volatile kind;
    unsigned unk_4;
    unsigned volatile duration;
    int volatile heavyVehicleChance;
};
static_assert(offsetof(SupportRequest, heavyVehicleChance) == 0xc);
struct __attribute__((may_alias)) SupportAssignment {
    SupportRequest* volatile request;
    SupportRequest* volatile leaderRequest;
    unsigned vectorTable;
    void** volatile cars;
    unsigned volatile capacity;
    int volatile count;
    unsigned char unk_18[0x5c];
    unsigned volatile duration;
    int volatile state;
};
static_assert(offsetof(SupportAssignment, cars) == 0xc);
static_assert(offsetof(SupportAssignment, count) == 0x14);
static_assert(offsetof(SupportAssignment, duration) == 0x74);
static_assert(offsetof(SupportAssignment, state) == 0x78);
struct __attribute__((may_alias)) SupportDeploymentArguments {
    void* volatile target;
    SupportAssignment* volatile assignment;
};
static_assert(sizeof(SupportDeploymentArguments) == 8);
using SetPose = void NFS_THISCALL(void*, const float*, const float*);
using SetGoal = void NFS_THISCALL(void*, const unsigned*);
struct SupportMoverTable {
    void* unk_0[23]; SetPose* pose; void* unk_60[10]; Notify* activate;
};
static_assert(offsetof(SupportMoverTable, pose) == 0x5c);
static_assert(offsetof(SupportMoverTable, activate) == 0x88);
struct SupportDriverTable {
    void* unk_0[12]; Word* mode; void* unk_34[3];
    Fill* offset; Vector* position; SetGoal* inPositionGoal;
    void* unk_4c[14]; Word* supportGoal;
};
static_assert(offsetof(SupportDriverTable, mode) == 0x30);
static_assert(offsetof(SupportDriverTable, offset) == 0x40);
static_assert(offsetof(SupportDriverTable, position) == 0x44);
static_assert(offsetof(SupportDriverTable, inPositionGoal) == 0x48);
static_assert(offsetof(SupportDriverTable, supportGoal) == 0x84);
struct SpawnPermissionTable { void* unk_0[9]; UpdateFlag* permitted; };
static_assert(offsetof(SpawnPermissionTable, permitted) == 0x24);
// The native entry borrows all four physical caller cells. Heading is read
// after subject(), spot after Advance(), and distance on both sides of Init.
struct __attribute__((may_alias)) SpawnPositionArguments {
    void* volatile target;
    float* volatile spot;
    float* volatile heading;
    volatile unsigned distance;
};
static_assert(sizeof(SpawnPositionArguments) == 16);
}  // namespace nfs::ai::cop
