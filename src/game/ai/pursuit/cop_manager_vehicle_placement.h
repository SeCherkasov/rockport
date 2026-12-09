#pragma once
#include <cstddef>
#include "core/original.h"
#include "game/world/roads/wroadnav.h"

namespace nfs::ai {
struct AICopManager;
namespace cop {
struct VehicleTable;
// Borrow the original incoming words: pursuit and vehicle have distinct,
// callback-sensitive capture points.
struct __attribute__((may_alias)) PlacementArguments {
    void* volatile pursuit;
    void* volatile vehicle;
};
static_assert(sizeof(PlacementArguments) == 8);

// Keep the native aliases exposed through output pointers. Kind-2's position
// replaces the saved body; route's target becomes fallback's base/disc offset.
struct __attribute__((may_alias)) PlacementScratch {
    unsigned char unk_00[0x13];
    volatile unsigned char side;
    void* volatile bodyOrPosition;
    unsigned char unk_18[3];
    volatile unsigned char accepted;
    volatile float heading[3];
    volatile float target[3];
    volatile unsigned turnOrSegment;
    AICopManager* volatile manager;
    volatile unsigned drawOrDirection;
    volatile float point[3];
    void* volatile other;
    volatile float place[3];
    volatile unsigned distance;
    volatile float aheadHeading[3];
    volatile float aheadPoint[3];
    volatile float disc[3];
    world::WRoadNav navigator;
    unsigned unk_36c[2];
    volatile int credit;
};
static_assert(offsetof(PlacementScratch, side) == 0x13);
static_assert(offsetof(PlacementScratch, bodyOrPosition) == 0x14);
static_assert(offsetof(PlacementScratch, accepted) == 0x1b);
static_assert(offsetof(PlacementScratch, heading) == 0x1c);
static_assert(offsetof(PlacementScratch, target) == 0x28);
static_assert(offsetof(PlacementScratch, turnOrSegment) == 0x34);
static_assert(offsetof(PlacementScratch, manager) == 0x38);
static_assert(offsetof(PlacementScratch, drawOrDirection) == 0x3c);
static_assert(offsetof(PlacementScratch, point) == 0x40);
static_assert(offsetof(PlacementScratch, other) == 0x4c);
static_assert(offsetof(PlacementScratch, place) == 0x50);
static_assert(offsetof(PlacementScratch, distance) == 0x5c);
static_assert(offsetof(PlacementScratch, aheadHeading) == 0x60);
static_assert(offsetof(PlacementScratch, aheadPoint) == 0x6c);
static_assert(offsetof(PlacementScratch, disc) == 0x78);
static_assert(offsetof(PlacementScratch, navigator) == 0x84);
static_assert(offsetof(PlacementScratch, credit) == 0x374);

// One placement transaction owns one temporary navigator at a time. Typed
// strategy stages share the native cells and explicit construction credits.
class VehiclePlacement {
public:
    static unsigned Run(AICopManager*, PlacementArguments&);
private:
    VehiclePlacement(AICopManager*, PlacementArguments&);
    void CaptureVehicle();
    bool PlaceOnSelectedRoad();
    bool PlaceAhead();
    void CapturePursuitTarget();
    bool TryRoute();
    bool TryFallback();
    unsigned Finish();
    void CapturePlacedVehicle();
    void ReadRouteVectors(const float*);
    void TurnRouteHeading();
    void AdvanceRoute();
    unsigned CheckRoute();
    void* ReadFallbackOrigin(void*);
    bool ReadFallbackHeading(const float*);
    void CompleteFallbackHeading(void*, bool);
    void DrawFallbackPoint();
    unsigned CheckFallback();
    void BeginNavigator(int credit);
    void SeatNavigator(bool fallback);
    unsigned PlaceNavigator();
    unsigned DestroyNavigator();
    static void RoutePhase(void*);
    static void FallbackPhase(void*);
    static void UnwindNavigator(void*);
    PlacementArguments& incoming;
    PlacementScratch scratch;
    void* heldVehicle;
    const VehicleTable* heldVehicleTable;
    void* heldBody;
    void* heldPursuit;
    void* subject;
    void* driver;
    bool modeOne;
    bool ahead;
    bool phaseAccepted;
    unsigned reply;
};
}
// AL is the predicate; upper EAX remains live. The actual-cell front uses RET8.
unsigned NFS_THISCALL PlaceInPursuit_430e60(void*, void*, void*);
}
