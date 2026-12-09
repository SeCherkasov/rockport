#pragma once

#include <cstddef>
#include "game/sim/registered_interface.h"
#include "game/ai/racing/aivehicleracecar.h"

namespace nfs::ai {

// AIVehicleHuman, as its methods read it: the AIVehicleRacecar (0x7CC
// bytes), the IHumanAI part at +0x7CC and the words after it. Methods of
// the IHumanAI part are entered with `this` at +0x7CC. The size is the
// size operand of the scalar deletion entry.
// The fields at +0x7CC, +0x7D0 are from the body at 0x00434FE0.
struct HumanVehicleLifecycleEntry;
struct AIVehicleHuman {
    static AIVehicleHuman* NFS_THISCALL Construct(AIVehicleHuman*, void* owner);
    void Destroy();
    static void* NFS_THISCALL Delete(void* self, unsigned flags);
    void SetWorldMoment(const void* point, const volatile unsigned& radiusWord);
    static void NFS_THISCALL ClearWorldMomentRadius(sim::RegisteredInterface*);
    void UpdateWrongWay();
    unsigned char IsDragSteering();
    void ChangeDragLane(unsigned char left);
    void ChangeDragLaneArgument(volatile unsigned& leftWord);
    void SetAIControl(unsigned char on);
    int IsPlayerSteering();
    void NFS_THISCALL Update(unsigned elapsedWord);
    void UpdateArgument(const volatile unsigned& elapsedWord);

private:
    friend struct HumanVehicleLifecycleEntry;
    struct Lifetime;
    AIVehicleHuman* Initialize(void* owner);
    void InstallHumanTables();
    void RegisterHumanInterface(Lifetime&, void* owner);
    void SaveCareerDrivingValue(Lifetime&);
    static void BuildHuman(void*);
    static void DestroyHuman(void*);
    static void UnwindHuman(void*);
    static void ReleaseHumanInterface(void*);
    struct Navigation;
    struct WrongWayProbe;
    struct ControlEvent;
    void* WrongWayState();
    static void RunWrongWayProbe(void* payload);
    static void DestroyWrongWayProbe(void* payload);
    void PublishWrongWay(const WrongWayProbe& probe);
    void ReleaseDriverAttachment();
    void AssignRacerGoal();
    static void ConstructControlEvent(void* payload);
    static void CancelControlEvent(void* payload);
    static void RunNavigationProbe(void* payload);
    static void DestroyNavigationProbe(void* payload);
    void ToggleSteering();
    void GatherNavigation(Navigation& operation);
    void UpdateNavigation(Navigation& operation);
    void AdvanceNavigation(Navigation& operation);
    void UpdatePendingPath(Navigation& operation);
    void UpdateDragNavigation(Navigation& operation);
    void ReportObservedInfraction();

public:
    ::nfs::ai::AIVehicleRacecar base;
    union {
        sim::RegisteredInterface humanInterface;
        struct { unsigned field_7cc; void* field_7d0; };
    };
    unsigned char field_7d4;
    unsigned char pad_7d5[0x3];
    union {
        struct { volatile unsigned worldMomentX, worldMomentY, worldMomentZ, worldMomentRadius; };
        struct { unsigned field_7d8, field_7dc, field_7e0, field_7e4; };
    };
    unsigned char field_7e8;
    unsigned char pad_7e9[0x3];
};

static_assert(offsetof(AIVehicleHuman, humanInterface) == 0x7cc);
static_assert(offsetof(AIVehicleHuman, worldMomentRadius) == 0x7e4);
static_assert(offsetof(AIVehicleHuman, base) == 0x0);
static_assert(offsetof(AIVehicleHuman, field_7cc) == 0x7cc);
static_assert(offsetof(AIVehicleHuman, field_7d0) == 0x7d0);
static_assert(offsetof(AIVehicleHuman, field_7d4) == 0x7d4);
static_assert(offsetof(AIVehicleHuman, field_7d8) == 0x7d8);
static_assert(offsetof(AIVehicleHuman, field_7dc) == 0x7dc);
static_assert(offsetof(AIVehicleHuman, field_7e0) == 0x7e0);
static_assert(offsetof(AIVehicleHuman, field_7e4) == 0x7e4);
static_assert(offsetof(AIVehicleHuman, field_7e8) == 0x7e8);
static_assert(sizeof(AIVehicleHuman) == 0x7ec);

}  // namespace nfs::ai
