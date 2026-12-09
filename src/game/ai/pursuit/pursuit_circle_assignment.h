#pragma once

#include "core/original.h"
#include "game/ai/pursuit/pursuit_formation_interfaces.h"
#include <cstddef>

namespace nfs::ai::formation {
// These are the original five incoming words. The second word becomes the
// floating-point loop cursor; it is distinct from the captured sort count.
struct __attribute__((may_alias)) CirclePlacementArguments {
    CircleRecord* volatile records;
    int volatile cursor;
    unsigned volatile radius;
    const void* unusedHeading;
    const void* unusedSide;
};

struct CirclePlacementScratch {
    float magnitudeOrStep;
    unsigned sine;
    unsigned zero;
    unsigned cosine;
    unsigned offset[3];
};

using CircleVector = void NFS_THISCALL(void*, const float*);
struct CircleParticipantTable {
    void* unk_00[7];
    Notify* commit;
    void* unk_20[10];
    CircleVector* clear;
    void* unk_4c;
    CircleVector* place;
};

// Sort and select an anchor, prepare the shared spacing cell, then publish
// offsets in orbital order. No distance or pursuit-policy decision lives here.
struct CircleAssignment {
    CirclePlacementArguments* incoming;
    int count;
    CircleRecord* heldRecords;
    int anchor;
    unsigned sortReply;
    CirclePlacementScratch scratch;

    explicit CircleAssignment(CirclePlacementArguments&);
    void SortAndSelectAnchor();
    void PrepareSpacing();
    unsigned PlaceParticipant(CircleRecord*, int iteration);
    unsigned PlaceParticipants();
    __attribute__((noipa)) static unsigned Run(CirclePlacementArguments&);
};

int CompareCircleAngle_40ab70(const void*, const void*);
void NFS_STDCALL AssignCopsInCircle_40abb0(
    CircleRecord*, int, unsigned radius, const void*, const void*);

static_assert(sizeof(CirclePlacementArguments) == 20);
static_assert(offsetof(CirclePlacementArguments, cursor) == 4);
static_assert(offsetof(CirclePlacementArguments, radius) == 8);
static_assert(offsetof(CircleAssignment, count) == 4);
static_assert(offsetof(CircleAssignment, heldRecords) == 8);
static_assert(offsetof(CircleAssignment, anchor) == 12);
static_assert(offsetof(CircleAssignment, sortReply) == 16);
static_assert(offsetof(CircleAssignment, scratch) == 20);
static_assert(sizeof(CirclePlacementScratch) == 28);
static_assert(offsetof(CirclePlacementScratch, offset) == 16);
static_assert(offsetof(CircleParticipantTable, commit) == 0x1c);
static_assert(offsetof(CircleParticipantTable, clear) == 0x48);
static_assert(offsetof(CircleParticipantTable, place) == 0x50);
}  // namespace nfs::ai::formation
