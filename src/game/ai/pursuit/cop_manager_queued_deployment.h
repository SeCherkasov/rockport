#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::ai {
struct AICopManager;
namespace cop {
// The vehicle is captured at entry; the original target word is read only
// after placement and activation callbacks (426929).
struct __attribute__((may_alias)) BehindTargetArguments {
    void* volatile target;
    void* volatile vehicle;
};
static_assert(sizeof(BehindTargetArguments) == 8);
struct BehindTargetPose {
    unsigned position[3];
    float direction[3];
};
static_assert(offsetof(BehindTargetPose, direction) == 0xc);
static_assert(sizeof(BehindTargetPose) == 0x18);
class BehindTargetDeployment {
public:
    BehindTargetDeployment(AICopManager& manager, BehindTargetArguments& arguments)
        : manager(manager), arguments(arguments), vehicle(arguments.vehicle) {}
    unsigned Run();
private:
    void ReadPlayerPose();
    void PlaceAndActivate();
    unsigned AttachOrPatrol();
    AICopManager& manager;
    BehindTargetArguments& arguments;
    void* vehicle;
    BehindTargetPose pose;
};
// Borrowed queue nodes; callbacks may replace the sentinel and links. The
// native allocator owns each granted node until Free consumes its packet.
struct __attribute__((may_alias)) PendingSpawnNode {
    PendingSpawnNode* volatile next;
    PendingSpawnNode* volatile previous;
    unsigned char request[0x3c];
};
struct __attribute__((may_alias)) PendingSpawnRing {
    unsigned allocator;
    PendingSpawnNode* volatile head;
    volatile unsigned count;
};
static_assert(offsetof(PendingSpawnNode, request) == 8);
static_assert(sizeof(PendingSpawnNode) == 0x44);
static_assert(sizeof(PendingSpawnRing) == 0xc);
class SpawnRequestPass {
public:
    explicit SpawnRequestPass(AICopManager& manager) : manager(manager) {}
    void Run();
private:
    PendingSpawnRing& Queue();
    bool TryGrant(PendingSpawnNode& node);
    void ReleaseGranted(PendingSpawnNode& node);
    AICopManager& manager;
};
}  // namespace cop
void NFS_THISCALL SpawnBehind_426850(void*, void*, void*);
}  // namespace nfs::ai
