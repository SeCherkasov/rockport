#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::ai {
struct AICopManager;
namespace cop {
// 42EC77 reinterprets this integer as F32 in the original incoming word.
// Both heat callbacks may change that cell before the following comparison.
struct __attribute__((may_alias)) HeatLevelArguments { volatile unsigned word; };
struct __attribute__((may_alias)) BreakerZone {
    BreakerZone* volatile next;
    BreakerZone* volatile previous;
    volatile unsigned centre[3];
    volatile float deadline;
    volatile float radius;
};
struct __attribute__((may_alias)) BreakerZoneRing {
    unsigned allocator;
    BreakerZone* volatile head;
    volatile unsigned count;
};
static_assert(sizeof(HeatLevelArguments) == 4);
static_assert(sizeof(BreakerZone) == 0x1c);
static_assert(offsetof(BreakerZone, centre) == 8);
static_assert(offsetof(BreakerZone, deadline) == 0x14);
static_assert(offsetof(BreakerZone, radius) == 0x18);
static_assert(sizeof(BreakerZoneRing) == 0xc);

// Each pass borrows the manager cache and zone ring. Neither the cache end
// nor the ring sentinel is cached across external calls.
class BreakerZonePass {
public:
    explicit BreakerZonePass(AICopManager& manager) : manager(manager) {}
    void Run();
private:
    bool MayProcess(void* vehicle);
    void StopInsideFirstZone(void* vehicle);
    void ExpireZones();
    BreakerZoneRing& Zones();
    AICopManager& manager;
};

class HeatLevelCommand {
public:
    HeatLevelCommand(AICopManager& manager, HeatLevelArguments& arguments)
        : manager(manager), arguments(arguments), player(nullptr),
          matchedPursuit(nullptr), foundPursuit(false) {}
    void Run();
private:
    void FindExistingPursuit();
    void RaisePlayerHeat();
    void* CreateAndAttachPursuit();
    void BindPlayerAndSpawn(void* pursuit);
    AICopManager& manager;
    HeatLevelArguments& arguments;
    void* player;
    void* matchedPursuit;
    bool foundPursuit;
};
}  // namespace cop
}  // namespace nfs::ai
