#pragma once
#include "game/world/collision/world_queries.h"

namespace nfs::init {
struct ReflectionListeners {
    virtual int Count() = 0;
    virtual const float* Point(int listener) = 0;
    virtual const float* Direction(int listener) = 0;
    virtual float Range(int listener) = 0;
    virtual void Deliver(int listener, unsigned contactWord) = 0;
};
// The three W coordinates are inherited scratch words at the i686 entry.
void SendBarrierReflections(const world::WorldQueryScene&, ReflectionListeners&,
                            float startW, float endW, float normalW);
}
