#pragma once

#include "game/ai/pursuit/cop_car_interfaces.h"
#include "game/world/roads/wroadnav.h"

namespace nfs::ai::driver {
// Views specific to the road-navigation consumers, not complete vtables.
struct ConstructionVehicleTable { unsigned char unk_00[0x44]; const unsigned* NFS_THISCALL (*kind)(void*); void* NFS_THISCALL (*attributes)(void*); unsigned char unk_4c[0xc]; unsigned NFS_THISCALL (*mode)(void*); };
static_assert(offsetof(ConstructionVehicleTable, attributes) == 0x48);
static_assert(offsetof(ConstructionVehicleTable, mode) == 0x58);
struct ActivationBaseTable { unsigned char unk_00[0x48]; void NFS_THISCALL (*activate)(void*); };
struct ActivationOwnerTable { unsigned char unk_00[0x74]; void* NFS_THISCALL (*voice)(void*); };
struct ActivationComponentTable { unsigned char unk_00[0x10]; void NFS_THISCALL (*activate)(void*); unsigned char unk_14[0x1c]; void NFS_THISCALL (*ready)(void*); };
struct ActivationPartTable { unsigned char unk_00[0x88]; void NFS_THISCALL (*spawn)(void*); };
struct ActivationListenerTable { unsigned char unk_00[0x84]; void NFS_THISCALL (*stop)(void*); };
static_assert(offsetof(ActivationComponentTable, ready) == 0x30);
struct RouteVehicleTable {
    unsigned char unk_00[4];
    void* NFS_THISCALL (*owner)(void*);
    void* NFS_THISCALL (*state)(void*);
    unsigned char unk_0c[0x3c];
    void* NFS_THISCALL (*navigation)(void*);
    unsigned char unk_4c[0x18];
    void* NFS_THISCALL (*target)(void*);
    unsigned char unk_68[0x4c];
    void* NFS_THISCALL (*road)(void*);
};
struct RouteOwnerTable {
    unsigned char unk_00[0x54];
    void* NFS_THISCALL (*body)(void*);
    unsigned char unk_58[0x10];
    void NFS_THISCALL (*velocity)(void*, float*);
};
struct RouteBodyTable {
    unsigned char unk_00[0x14];
    long double NFS_THISCALL (*speed)(void*);
    unsigned char unk_18[8];
    const float* NFS_THISCALL (*position)(void*);
    unsigned char unk_24[0xc];
    long double NFS_THISCALL (*extent)(void*);
    void NFS_THISCALL (*forward)(void*, float*);
    void NFS_THISCALL (*right)(void*, float*);
    unsigned char unk_3c[0x10];
    void NFS_THISCALL (*dimensions)(void*, float*);
};
static_assert(offsetof(RouteVehicleTable, navigation) == 0x48);
static_assert(offsetof(RouteVehicleTable, road) == 0xb4);
static_assert(offsetof(RouteOwnerTable, velocity) == 0x68);
static_assert(offsetof(RouteBodyTable, dimensions) == 0x4c);
using copcar::TableOf;
using copcar::Wide;
using copcar::Round;
using copcar::CopyPoint;
using Query = void* NFS_THISCALL(void*);
using Plain = void NFS_THISCALL(void*);
using Raw = unsigned NFS_THISCALL(void*);
using Flag = unsigned char NFS_THISCALL(void*);
using Kind = int NFS_THISCALL(void*);
using Scalar = long double NFS_THISCALL(void*);
using Word = void NFS_THISCALL(void*, unsigned);
using Output = void NFS_THISCALL(void*, float*);
using Point = const float* NFS_THISCALL(void*);
using Ground = const float* NFS_THISCALL(void*, float*);
using Ask = unsigned char NFS_THISCALL(void*, unsigned);
using Fetch = unsigned char NFS_THISCALL(void*, float*);

struct VehicleTable {
    void* unk_00;
    Query* owner;
    Query* state;
    unsigned char unk_0c[0x18];
    Query* command;
    unsigned char unk_28[0x14];
    void NFS_THISCALL (*setPoint)(void*, const float*);
    unsigned char unk_40[8];
    Query* navigation;
    unsigned char unk_4c[4];
    Word* setMode;
    unsigned char unk_54[0x10];
    Query* target;
    unsigned char unk_68[0x30];
    Plain* leaveGround;
    Plain* enterGround;
    Query* car;
    unsigned char unk_a4[0x10];
    Query* road;
};
struct StateTable {
    unsigned char unk_00[0x20];
    Flag* stage;
    unsigned char unk_24[0x0c];
    Kind* raceMode;
    unsigned char unk_34[4];
    Kind* kind;
    unsigned char unk_3c[0x7c];
    Output* position;
};
struct BodyTable {
    unsigned char unk_00[0x20];
    Point* position;
    unsigned char unk_24[8];
    Scalar* speed;
    unsigned char unk_30[0x18];
    Ground* ground;
};
// Call-site views shared by the human policy and racer physics decision.
struct DriverStateTable {
    unsigned char unk_00[0x0c];
    Point* position;
    unsigned char unk_10[0x10];
    Flag* stage;
    unsigned char unk_24[0x0c];
    Kind* raceMode;
    unsigned char unk_34[4];
    Kind* kind;
    unsigned char unk_3c[0x54];
    Scalar* speed;
    unsigned char unk_94[0x24];
    Output* heading;
    Flag* stopped;
    unsigned char unk_c0[4];
    Flag* simplePhysics;
};
struct DriverOwnerTable {
    unsigned char unk_00[0x20];
    Query* target;
    Flag* suspended;
};
struct DriverTargetTable { unsigned char unk_00[0x40]; Flag* steeringLocked; };
struct OwnedDriverTable { Word* destroy; };
static_assert(offsetof(DriverStateTable, position) == 0xc);
static_assert(offsetof(DriverStateTable, stage) == 0x20);
static_assert(offsetof(DriverStateTable, raceMode) == 0x30);
static_assert(offsetof(DriverStateTable, kind) == 0x38);
static_assert(offsetof(DriverStateTable, speed) == 0x90);
static_assert(offsetof(DriverStateTable, heading) == 0xb8);
static_assert(offsetof(DriverStateTable, stopped) == 0xbc);
static_assert(offsetof(DriverStateTable, simplePhysics) == 0xc4);
static_assert(offsetof(DriverOwnerTable, target) == 0x20);
static_assert(offsetof(DriverOwnerTable, suspended) == 0x24);
static_assert(offsetof(DriverTargetTable, steeringLocked) == 0x40);
struct TrackerTable {
    unsigned char unk_00[4];
    Scalar* heat;
    unsigned char unk_08[0x1c];
    Flag* sighted;
    unsigned char unk_28[0x28];
    Query* target;
};
struct RefereeTable {
    unsigned char unk_00[0x24];
    Flag* suspended;
};
struct CatchUpHolderTable {
    unsigned char unk_00[0xd4];
    Fetch* easing;
};
struct ChiefTable {
    unsigned char unk_00[4];
    Ask* enabled;
    unsigned char unk_08[0x24];
    Word* notice;
};
struct AirTable {
    unsigned char unk_00[0x1c];
    Scalar* noise;
    unsigned char unk_20[0x54];
    Flag* canRequestSupport;
};
struct AirControlsTable {
    unsigned char unk_00[0x14];
    Word* control14;
    Word* control18;
    Word* control1c;
    Word* control20;
    Word* control24;
    unsigned char unk_28[4];
    Word* control2c;
};
struct SteeringTable {
    unsigned char unk_00[0x0c];
    Raw* active;
    Word* setActive;
};
struct BrainTable {
    unsigned char unk_00[8];
    Plain* update;
};
struct CarTable {
    unsigned char unk_00[0x28];
    Flag* acceptsInfractions;
    unsigned char unk_2c[0x60];
    Flag* isRoadVehicle;
    unsigned char unk_90[0x98];
    Scalar* speed;
};
static_assert(offsetof(VehicleTable, command) == 0x24);
static_assert(offsetof(VehicleTable, setPoint) == 0x3c);
static_assert(offsetof(VehicleTable, navigation) == 0x48);
static_assert(offsetof(VehicleTable, setMode) == 0x50);
static_assert(offsetof(VehicleTable, target) == 0x64);
static_assert(offsetof(VehicleTable, leaveGround) == 0x98);
static_assert(offsetof(VehicleTable, enterGround) == 0x9c);
static_assert(offsetof(VehicleTable, car) == 0xa0);
static_assert(offsetof(VehicleTable, road) == 0xb4);
static_assert(offsetof(StateTable, stage) == 0x20);
static_assert(offsetof(StateTable, raceMode) == 0x30);
static_assert(offsetof(StateTable, kind) == 0x38);
static_assert(offsetof(StateTable, position) == 0xb8);
static_assert(offsetof(BodyTable, position) == 0x20);
static_assert(offsetof(BodyTable, speed) == 0x2c);
static_assert(offsetof(BodyTable, ground) == 0x48);
static_assert(offsetof(TrackerTable, sighted) == 0x24);
static_assert(offsetof(TrackerTable, target) == 0x50);
static_assert(offsetof(RefereeTable, suspended) == 0x24);
static_assert(offsetof(CatchUpHolderTable, easing) == 0xd4);
static_assert(offsetof(ChiefTable, notice) == 0x2c);
static_assert(offsetof(AirTable, canRequestSupport) == 0x74);
static_assert(offsetof(AirControlsTable, control2c) == 0x2c);
static_assert(offsetof(SteeringTable, active) == 0xc);
static_assert(offsetof(CarTable, speed) == 0x128);

// Native controller call-site views; word outputs transport binary32 unchanged.
struct ControlVehicleTable {
    unsigned char unk_00[4]; Query* owner; Query* state;
    unsigned char unk_0c[8]; Flag* player; Flag* channels;
    unsigned char unk_1c[0x20];
    void NFS_THISCALL (*setPoint)(void*, const void*);
    unsigned char unk_40[8]; Query* navigation;
};
struct GearTable { unsigned char unk_00[4]; Kind* kind; unsigned char unk_08[4]; Word* setKind; unsigned char unk_10[4]; Flag* reversing; };
struct ControlsTable { unsigned char unk_00[8]; Query* pulse; unsigned char unk_0c[8]; Word* steering; Word* gas; Word* brake; unsigned char unk_20[4]; Word* handbrake; unsigned char unk_28[4]; Word* auxiliary; };
struct ControlStateTable {
    unsigned char unk_00[0x20]; Flag* airborne;
    unsigned char unk_24[0x0c]; Plain* touch;
    unsigned char unk_34[0x24]; Kind* kind;
    unsigned char unk_5c[0x1c]; Flag* engaged;
    unsigned char unk_7c[0x14]; Scalar* speed;
};
struct ControlTargetTable { unsigned char unk_00[4]; Point* position; unsigned char unk_08[0x9c]; Point* matrix; };
struct ControlRateTable { unsigned char unk_00[0x6c]; Scalar* period; };
struct ControlOwnerTable { unsigned char unk_00[0x54]; Query* body; unsigned char unk_58[8]; Point* position; };
struct ControlBodyTable { unsigned char unk_00[0x24]; Point* velocity; unsigned char unk_28[8]; Scalar* speed; Output* forward; };
static_assert(offsetof(ControlVehicleTable, player) == 0x14);
static_assert(offsetof(ControlVehicleTable, channels) == 0x18);
static_assert(offsetof(ControlVehicleTable, navigation) == 0x48);
static_assert(offsetof(GearTable, reversing) == 0x14);
static_assert(offsetof(ControlsTable, auxiliary) == 0x2c);
static_assert(offsetof(ControlStateTable, engaged) == 0x78);
static_assert(offsetof(ControlStateTable, speed) == 0x90);
static_assert(offsetof(ControlTargetTable, matrix) == 0xa4);
static_assert(offsetof(ControlRateTable, period) == 0x6c);
static_assert(offsetof(ControlOwnerTable, position) == 0x60);
static_assert(offsetof(ControlBodyTable, forward) == 0x34);
inline unsigned RoundedWord(long double value) {
    unsigned word;
    asm volatile("fstps %0" : "=m"(word) : "t"(value) : "st", "memory");
    return word;
}

inline void* VehicleAI(void* self) {
    return static_cast<unsigned char*>(self) + 0x4c;
}
template<class T> T& Cell(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
inline unsigned Bits(float value) {
    unsigned word;
    __builtin_memcpy(&word, &value, 4);
    return word;
}
inline float Float(unsigned word) {
    float value;
    __builtin_memcpy(&value, &word, 4);
    return value;
}
// Raw return views are used only where native forwards EAX after changing AL.
inline unsigned ReplaceLowByte(unsigned word, unsigned char byte) {
    return (word & 0xffffff00u) | byte;
}
}  // namespace nfs::ai::driver
