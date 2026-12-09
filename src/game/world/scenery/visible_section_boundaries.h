#pragma once

#include "core/original.h"

namespace nfs::world {
// The ring head is the first field of VisibleSectionManager; corners follow
// each boundary's fixed prefix at +0x24.
struct __attribute__((may_alias)) SceneryBoundaryLinks {
    SceneryBoundaryLinks* next;
    SceneryBoundaryLinks* previous;
};
struct __attribute__((may_alias)) SceneryBoundary {
    SceneryBoundaryLinks links;
    short section;
    signed char cornerCount;
    unsigned char unk_0b;
    float lower[2];
    float upper[2];
    unsigned char unk_1c[8];
};
struct __attribute__((may_alias)) NearestBoundaryArguments {
    const float* point;
    float* score;
};
struct __attribute__((may_alias)) CollectBoundaryArguments {
    SceneryBoundary** output;
    int capacity;
    const float* point;
    unsigned cutoffBits;
};

// Searches and move-to-front ownership of the manager's boundary ring.
class VisibleSectionBoundaryQueries {
public:
    explicit VisibleSectionBoundaryQueries(SceneryBoundaryLinks& ring) : ring_(ring) {}
    SceneryBoundary* Nearest(volatile NearestBoundaryArguments& incoming);
    SceneryBoundary* Find(volatile unsigned& actualPointBits);
    int Collect(volatile CollectBoundaryArguments& incoming);
    static SceneryBoundary* NearestIncoming(SceneryBoundaryLinks*, volatile NearestBoundaryArguments*);
    static SceneryBoundary* FindIncoming(SceneryBoundaryLinks*, volatile unsigned*);
    static int CollectIncoming(SceneryBoundaryLinks*, volatile CollectBoundaryArguments*);

private:
    static bool Contains(SceneryBoundary&, const float*);
    void Promote(SceneryBoundary&);
    SceneryBoundaryLinks& ring_;
};

SceneryBoundary* NFS_THISCALL FindNearestVisibleSectionBoundary(
    SceneryBoundaryLinks*, const float* point, float* score);
SceneryBoundary* NFS_THISCALL FindVisibleSectionBoundary(
    SceneryBoundaryLinks*, const float* point);
int NFS_THISCALL CollectVisibleSectionBoundaries(
    SceneryBoundaryLinks*, SceneryBoundary** output, int capacity,
    const float* point, float cutoff);
int NFS_THISCALL FindVisibleSectionNumber(SceneryBoundaryLinks*, const float* point);
} // namespace nfs::world
