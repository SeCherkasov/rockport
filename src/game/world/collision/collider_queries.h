#pragma once
#include "game/world/collision/world_queries.h"
#include "game/world/collision/collider_refresh_query.h"
#include <vector>

namespace nfs::world {
inline int CollisionListsAreEmpty(std::size_t instances, std::size_t barriers) {
    return instances == 0 && barriers == 0 ? 1 : 0;
}
#if !defined(__i386__)
// A view of live broadphase collections. The world runtime owns and refreshes
// both containers; the consumer observes their current contents on every call.
struct WCollider {
    WCollider(const std::vector<const CollisionQueryInstance*>& instances,
              const std::vector<CollisionBarrier>& barriers,
              const std::vector<CollisionTriangleGroup>* triangles=nullptr)
        : instances_(instances), barriers_(barriers),triangles_(triangles) {}
    int IsEmpty() const;
    static void Refresh(ColliderRefreshContext& context, const float* position, float radius, bool full);
    static void Refresh(ColliderRefreshContext& context, const float* segment);
    CollisionInstances Instances() const { return instances_; }
    std::span<const CollisionBarrier> Barriers() const { return barriers_; }
    std::span<const CollisionTriangleGroup> TriangleGroups() const {
        return triangles_?std::span<const CollisionTriangleGroup>(*triangles_):std::span<const CollisionTriangleGroup>{};
    }

  private:
    const std::vector<const CollisionQueryInstance*>& instances_;
    const std::vector<CollisionBarrier>& barriers_;
    const std::vector<CollisionTriangleGroup>* triangles_;
};
#endif
} // namespace nfs::world
