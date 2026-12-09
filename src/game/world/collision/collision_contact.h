#pragma once
#include "game/world/collision/instance_query.h"
#include <array>
#include <span>

namespace nfs::world {
struct CollisionBarrier {
    std::array<unsigned, 8> points;
    const void* surface;
    unsigned distanceBits;
};
struct CollisionContact {
    std::array<unsigned, 4> point;
    std::array<unsigned, 4> normal;
    CollisionBarrier barrier;
    unsigned unknown48;
    unsigned unknown4c;
    unsigned char flags;
    unsigned char kind;
    unsigned short unknown52;
    const CollisionQueryInstance* instance;
};
bool TakeNearestCrossedBarrier(unsigned char filter, std::span<const CollisionBarrier> barriers,
                               const float* segment, CollisionContact& contact);
bool TakeNearestCrossedEdge(unsigned char filter, CollisionInstances instances, const float* segment,
                            CollisionContact& contact);
} // namespace nfs::world
