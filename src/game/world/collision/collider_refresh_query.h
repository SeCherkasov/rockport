#pragma once
#include <cstddef>

namespace nfs::world {
struct ColliderBounds {
    float position[3];
    float radius;
    float start[3];
    float startRadius;
    float probe[3];
    float probeRadius;
    float last[3];
};
static_assert(sizeof(ColliderBounds) == 0x3c);
static_assert(offsetof(ColliderBounds, probe) == 0x20);
// These are integer collection/lifetime operations. Implementations must own
// the live collision lists; no default or empty service is supplied.
struct ColliderRefreshServices {
    virtual bool WorldHasCollision() const = 0;
    virtual void ClearDormantLists() = 0;
    virtual void ClearSelectedLists(unsigned char mask) = 0;
    virtual void RefreshPrimaryLists(unsigned mask) = 0;
    virtual void RefreshSecondaryLists(unsigned mask) = 0;
    virtual ~ColliderRefreshServices() = default;
};
struct ColliderRefreshContext {
    ColliderBounds& bounds;
    unsigned char& armed;
    unsigned& wanted;
    ColliderRefreshServices& lists;
};
bool ColliderContainsSphere(const ColliderBounds& bounds, const float* position, float radius);
void RefreshColliderQuery(ColliderRefreshContext& context, const float* position, float radius, bool full);
void RefreshColliderSegment(ColliderRefreshContext& context, const float* segment);
unsigned SelectColliderPointFlags(const ColliderBounds& bounds, bool armed, unsigned wanted,
                                  const float* point, float margin);
unsigned SelectColliderSegmentFlags(const ColliderBounds& bounds, bool armed, unsigned wanted,
                                    const float* segment);
} // namespace nfs::world
