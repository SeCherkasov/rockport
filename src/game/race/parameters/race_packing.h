#pragma once

#include "game/math/calculation.h"
#include "game/race/parameters/packed_race_record.h"

namespace nfs::race {

// Every query is required. Calls borrow the live context and may change the
// destination or subsequent replies; the writer preserves their call order.
struct RacePackingQueries {
    const void* context;
    unsigned (*collectionKey)(const void*);
    unsigned (*eventHash)(const void*);
    int (*recordInteger)(const void*);
    float (*raceLengthMeters)(const void*);
    math::Calculation (*normalizedScalar)(const void*);
    int (*packedInteger)(const void*);
    math::Calculation (*cashValue)(const void*);
    unsigned (*nameHash)(const void*);
    math::Calculation (*recordScalar)(const void*);
    int (*lapCount)(const void*);
    int (*bandIndexOrCops)(const void*);
    int (*raceType)(const void*);
    int (*regionIndex)(const void*);
    unsigned char (*readFlag)(const void*, unsigned key, unsigned bit);
    bool (*recordBit)(const void*);
    float (*readFloat)(const void*, unsigned key);
    unsigned char (*isCollectorsEdition)(const void*);
    const char* (*eventID)(const void*);
    void (*boundingBox)(const void*, float* low, float* high);
};

void PackRaceRecord(const RacePackingQueries& queries, PackedRaceRecord* out);

} // namespace nfs::race
