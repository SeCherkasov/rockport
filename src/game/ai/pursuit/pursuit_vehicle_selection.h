#pragma once

#include "core/original.h"
#include "game/ai/pursuit/aipursuit.h"
#include <cstddef>

namespace nfs::ai {
namespace selection {
struct Record {
    unsigned unk_00[2];
    unsigned kind;
    const char* name;
    int amount;
    unsigned weight;
};
struct Choice {
    unsigned volatile kind;
    unsigned volatile available;
    unsigned volatile weight;
};
// 42BB14's copied probability becomes 42BB86's count output word. Do not
// initialize this cell between the range call and SplitAcrossRecords.
union __attribute__((may_alias)) ChanceOrCount {
    unsigned chance;
    int filled;
};
using Object = void* NFS_THISCALL(void*);
using Notify = void NFS_THISCALL(void*);
struct PursuitTable { void* unk_00[0x50]; Object* attributes; };
struct ListenerTable { void* unk_00[0x86]; Notify* heliRequested; };
struct ListenerOwner { unsigned char unk_00[0xe0]; void* volatile sink; };

struct VehicleSelection {
    AIPursuit* pursuit;
    void* attributes;
    bool ranked;
    ChanceOrCount sharedWord;
    Record records[8];
    Choice choices[8];
    int filled;

    explicit VehicleSelection(AIPursuit& owner) : pursuit(&owner) {}
    bool Eligible() const;
    void OfferHelicopter();
    bool DrawHelicopter(const void* probability);
    void NotifyHelicopter();
    void BuildRecords();
    unsigned MeasureDemand();
    unsigned AssignWeights();
    const char* DrawGroundVehicle(unsigned weightTotal);
    const char* Choose();
};

static_assert(sizeof(Record) == 0x18);
static_assert(offsetof(Record, name) == 0xc);
static_assert(offsetof(Record, amount) == 0x10);
static_assert(offsetof(Record, weight) == 0x14);
static_assert(sizeof(Choice) == 0xc);
static_assert(offsetof(VehicleSelection, sharedWord) == 0xc);
static_assert(offsetof(AIPursuit, requestedVehicleDemand) == 0x1a8);
static_assert(offsetof(PursuitTable, attributes) == 0x140);
static_assert(offsetof(ListenerTable, heliRequested) == 0x218);
static_assert(offsetof(ListenerOwner, sink) == 0xe0);
}  // namespace selection

const char* NFS_THISCALL RequestCopVehicle_42ba50(void* pursuitInterface);
}  // namespace nfs::ai
