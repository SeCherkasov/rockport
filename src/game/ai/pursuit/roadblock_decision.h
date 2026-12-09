#pragma once

#include "game/math/calculation.h"

namespace nfs::ai {

struct RoadblockLeaderInputs {
    const volatile unsigned char& primaryGate;
    const volatile unsigned char& secondaryGate;
    void* const volatile& pendingAttachment;
    const volatile float& requestDelay;
    const volatile float& elapsed;
    void* pursuit;
    void* (*support)(void*);
    const float* (*minimumDelay)(void* support);
    void* (*leader)(void* pursuit);
};

void* SelectRoadblockLeader(const RoadblockLeaderInputs&);

// The mode provider is captured before the next delay becomes observable.
struct RoadblockDecisionQueries {
    void* pursuit;
    void* (*selectLeader)(void*);
    void* (*modeTable)(void*);
    unsigned char (*mode)(void*, void* table);
    unsigned (*chance)(void*, void* leader, unsigned char mode);
};

unsigned RoadblockDistanceChance(math::Calculation distance, float maximumDistance,
                                 const volatile float& scale);

int RequestRoadblockDecision(const RoadblockDecisionQueries&, volatile float& delay,
                             volatile unsigned char& ready, unsigned& chanceWord);
} // namespace nfs::ai
