#pragma once
#include "game/world/collision/instance_query.h"
#include "game/world/collision/collision_contact.h"
#include "game/world/legacy/wworldpos.h"
#include "game/math/calculation.h"
#include <array>
#include <span>

namespace nfs::world {
struct CollisionTriangle {
    std::array<unsigned, 12> words;
    const void* surface;
};
struct CollisionTriangleGroup {
    std::span<const CollisionTriangle> triangles;
};
struct WorldQueryScene {
    CollisionInstances instances;
    std::span<const CollisionTriangleGroup> triangleGroups;
    const void* defaultSurface;
};
// These consumers execute against the supplied live scene. Loading and owning
// the scene and publishing the context belong to the world runtime.
bool FindClosestWorldFace(WWorldPos& position, CollisionInstances instances, const void* start,
                          const void* end);
bool TakeNearestWorldContact(WWorldPos& position, CollisionInstances instances, const float* point);
bool RefreshWorldSpan(WWorldPos& position, std::span<const CollisionTriangleGroup> groups, const float* point,
                      bool keep);
unsigned char FindWorldFaceAtPoint(WWorldPos& position, CollisionInstances instances, const float* point,
                                   bool keep);
bool UpdateWorldPosition(WWorldPos& position, const WorldQueryScene& scene, const float* point, float* normal,
                         bool keep, bool useTriangleGroups, int commit);
math::Calculation WorldPositionHeight(WWorldPos& position, const float* point);
bool CheckWorldSegment(const WorldQueryScene& scene, unsigned char filter, const float* segment,
                       CollisionContact& contact, unsigned flags);
bool QuickWorldHeight(const WorldQueryScene& scene, const float* point, float* height, float* normal);
bool WorldHeightAtPoint(const WorldQueryScene& scene, const float* point, float* height, float* normal);
math::Calculation TopologyElevation(const WorldQueryScene& scene, const float* source, unsigned char* hit);
} // namespace nfs::world
