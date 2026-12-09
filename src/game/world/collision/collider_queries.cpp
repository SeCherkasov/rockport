#include "game/world/collision/collider_queries.h"
#if !defined(__i386__)
namespace nfs::world {
void WCollider::Refresh(ColliderRefreshContext& context, const float* position, float radius, bool full) {
    RefreshColliderQuery(context, position, radius, full);
}
void WCollider::Refresh(ColliderRefreshContext& context, const float* segment) {
    RefreshColliderSegment(context, segment);
}
int WCollider::IsEmpty() const { return CollisionListsAreEmpty(instances_.size(), barriers_.size()); }
} // namespace nfs::world
#endif
