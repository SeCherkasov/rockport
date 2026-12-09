#pragma once

#include "game/world/roads/road_projection.h"
#include <cstddef>
#include <vector>

namespace nfs::world {
struct WRoadNav;
struct RoadSearchSource {
    RoadRecordSource records;
    const unsigned char* (*roads)(void*);
    float (*lengthScale)(void*);
    float costQuantum = 0.25f;
};
struct RoadSearchRequest {
    short sourceSegment;
    unsigned char sourceEnd;
    short targetSegment;
    int targetEnd; // -1 admits either endpoint when no heading was supplied.
    float target[3];
    float position[3];
    float direction[3];
    unsigned mode;
    const unsigned char* allowedShortcuts;
    bool alreadyWalked = false;
    unsigned nodeCapacity = 3072;
    void* shortcutContext = nullptr;
    bool (*allowShortcut)(void*, unsigned, unsigned&, unsigned&) = nullptr;
    void* reverseContext = nullptr;
    unsigned char (*reverseSource)(void*) = nullptr;
    // Publication precedes reversal/trail callbacks. A negative mode/count
    // leaves that caller field alone; the path remains borrowed from result.
    void (*publishRoute)(void*, int mode, int count, const unsigned short*) = nullptr;
};
struct RoadSearchResult {
    std::vector<unsigned short> path;
    unsigned status = 0; // 1=goal, 2=pool-limited partial route, 3=no route.
    unsigned expanded = 0;
    unsigned short travelledCost = 0;
    unsigned short estimatedCost = 0;
    bool reversed = false;
    int navigationMode = -1; // -1 leaves the caller's mode unchanged.
};

bool RoadSearchSourceAllowed(const RoadSearchSource&, const RoadSearchRequest&);

// The synchronous numerical search behind 788FA0. Tables keep their original
// packed strides; workspace ownership uses the host ABI, independently of the
// legacy activity, slot-pool and asynchronous request-ring lifecycle.
bool FindRoadPathNow(const RoadSearchSource&, const RoadSearchRequest&, RoadSearchResult&);

struct RoadSearchBindings {
    RoadSearchSource source;
    bool (*alreadyWalked)(const WRoadNav&, int);
    bool (*allowShortcut)(void*, unsigned, unsigned&, unsigned&);
};
} // namespace nfs::world
