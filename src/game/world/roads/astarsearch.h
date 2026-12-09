#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/world/roads/astar_node.h"

namespace nfs::world {

// A pooled search owns its open/closed node rings and completed route node.
struct AStarSearch {
    unsigned field_0;
    void* queued_next;
    void* queued_previous;
    unsigned field_c;
    void* result_node;
    unsigned field_14;
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
    unsigned field_24;
    const unsigned char* field_28;
    void* field_2c;
    unsigned char* field_30;
    int field_34;
    float field_38;
    float field_3c;
    float field_40;
    unsigned char* field_44;
    unsigned char* field_48;
    void* field_4c;
    void* closed_previous;

    AStarSearch* InitializeArguments(const volatile unsigned* arguments);
    void Destroy();
    AStarSearch* DeleteArgument(const volatile unsigned char& flags);

    // Service reuses its real incoming budget word for abandon and timing.
    static float NFS_THISCALL Service(AStarSearch* self, float budget);
    float ServiceArgument(volatile unsigned& budget);
    static SearchNode* NFS_THISCALL FindOpenNode(AStarSearch* self, const void* end, int link);
    static SearchNode* NFS_THISCALL FindClosedNode(AStarSearch* self, const void* end, int link);

private:
    struct Lifetime;
    static void Construct(void* payload);
    static void SeedSearch(void* payload);
    static void DestroyNodes(void* payload);
    static void ReleaseCredit(void* payload);
    static void ReleaseRemaining(void* payload);

    // Copy the five Setup words without loading either floating-point value.
    static SearchNode* SetupNodeWords(SearchNode* allocation, SearchNode* parent, const void* road,
                                int link, const volatile void* cost,
                                const volatile void* reach);

    struct Working;
    static void RunService(void* payload);
    static void ReleaseServiceCredit(void* payload);
    static void BeginService(Working& work);
    static void ExpandOpenNodes(Working& work);
    static void RelaxLink(Working& work, void* node, void* road, int link);
    static void PublishRoute(Working& work);
    static void CheckDuplicateLinks(Working& work, int count);
    static void FinishTiming(Working& work);
};

// The compatibility entry borrows the actual four incoming stack cells.
AStarSearch* NFS_THISCALL AStarSearch_AStarSearch(
    void* self, void* source, const void* target, const float* heading,
    const unsigned char* allowed);

static_assert(sizeof(AStarSearch) == 0x54);
static_assert(offsetof(AStarSearch, queued_next) == 0x4);
static_assert(offsetof(AStarSearch, queued_previous) == 0x8);
static_assert(offsetof(AStarSearch, result_node) == 0x10);
static_assert(offsetof(AStarSearch, closed_previous) == 0x50);
static_assert(offsetof(AStarSearch, field_0) == 0x0);
static_assert(offsetof(AStarSearch, field_c) == 0xc);
static_assert(offsetof(AStarSearch, field_14) == 0x14);
static_assert(offsetof(AStarSearch, field_18) == 0x18);
static_assert(offsetof(AStarSearch, field_1c) == 0x1c);
static_assert(offsetof(AStarSearch, field_20) == 0x20);
static_assert(offsetof(AStarSearch, field_24) == 0x24);
static_assert(offsetof(AStarSearch, field_28) == 0x28);
static_assert(offsetof(AStarSearch, field_2c) == 0x2c);
static_assert(offsetof(AStarSearch, field_30) == 0x30);
static_assert(offsetof(AStarSearch, field_34) == 0x34);
static_assert(offsetof(AStarSearch, field_38) == 0x38);
static_assert(offsetof(AStarSearch, field_3c) == 0x3c);
static_assert(offsetof(AStarSearch, field_40) == 0x40);
static_assert(offsetof(AStarSearch, field_44) == 0x44);
static_assert(offsetof(AStarSearch, field_48) == 0x48);
static_assert(offsetof(AStarSearch, field_4c) == 0x4c);

}  // namespace nfs::world
