#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::ai {
using RoadblockGap = long double NFS_THISCALL(void*, unsigned, float*, void**);
using ProximityObject = void* NFS_THISCALL(void*);
using ProximityReply = unsigned NFS_THISCALL(void*);
using ProximityPosition = const float* NFS_THISCALL(void*);

struct ProximityTable {
    void* unk_00[7];
    ProximityObject* owner;
};
// Observed prefix of the AIRoadBlock interface at complete-object +0x48.
// This is borrowed state; its construction and complete size are not claimed.
struct __attribute__((may_alias)) RoadblockProximityState {
    ProximityTable* volatile table;
    unsigned char unk_04[8];
    void** volatile begin;
    void** volatile end;
    unsigned char unk_14[0x20];
    float origin[3];
    unsigned char unk_40[0xc];
    unsigned movedTo[3];
    float dwell;
    volatile unsigned char sustained;
};
struct ProximityOwnerTable {
    void* unk_00[2];
    ProximityObject* body;
    void* unk_0c[66];
    ProximityReply* state;
    void* unk_118[10];
    ProximityReply* prepare;
};
struct ProximityVehicleTable {
    void* unk_00[3];
    ProximityPosition* position;
    void* unk_10[27];
    ProximityReply* excluded;
    void* unk_80[2];
    ProximityReply* active;
};
struct __attribute__((may_alias)) ProximityArguments {
    volatile unsigned elapsed;
    float* volatile flat;
    void** volatile nearest;
};
static_assert(offsetof(ProximityTable, owner) == 0x1c);
static_assert(offsetof(RoadblockProximityState, begin) == 0xc);
static_assert(offsetof(RoadblockProximityState, end) == 0x10);
static_assert(offsetof(RoadblockProximityState, origin) == 0x34);
static_assert(offsetof(RoadblockProximityState, movedTo) == 0x4c);
static_assert(offsetof(RoadblockProximityState, dwell) == 0x58);
static_assert(offsetof(RoadblockProximityState, sustained) == 0x5c);
static_assert(offsetof(ProximityOwnerTable, body) == 8);
static_assert(offsetof(ProximityOwnerTable, state) == 0x114);
static_assert(offsetof(ProximityOwnerTable, prepare) == 0x140);
static_assert(offsetof(ProximityVehicleTable, position) == 0xc);
static_assert(offsetof(ProximityVehicleTable, excluded) == 0x7c);
static_assert(offsetof(ProximityVehicleTable, active) == 0x88);
static_assert(sizeof(ProximityArguments) == 12);
static_assert(offsetof(ProximityArguments, flat) == 4);
static_assert(offsetof(ProximityArguments, nearest) == 8);

// One proximity pass: repeated reference queries, candidate observations,
// independent spatial minima, then the existing sustained-proximity state.
class RoadblockProximity {
public:
    RoadblockProximity(RoadblockProximityState& state, ProximityArguments& arguments)
        : state(state), arguments(arguments) {}
    long double Measure();
private:
    struct Minima { unsigned nearest, flat; };
    bool CaptureReference(const float*& reference);
    void Scan(const float* reference, Minima& minima);
    bool PublishFlatAndCheckRange(Minima& minima);
    bool UpdateDwell(const float* reference, Minima& minima);
    long double Reply(Minima& minima, bool sustain);
    RoadblockProximityState& state;
    ProximityArguments& arguments;
};
}  // namespace nfs::ai
