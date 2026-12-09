#pragma once
#include <cstddef>
#include <span>

namespace nfs::world {
// Numeric transform fields remain borrowed. Mesh offsets are relative to the
// packed geometry block; runtime surface references use native pointers.
struct CollisionQueryInstance {
    const void* transform;
    const std::byte* geometry;
    std::span<const void* const> surfaces;
    unsigned char flags;
};
using CollisionInstances = std::span<const CollisionQueryInstance* const>;
void BuildCollisionInstanceFrame(const CollisionQueryInstance& instance, float* frame, bool keepTranslation);
bool ScanCollisionStrip(unsigned filter, const float* point, const float* base, const std::byte* record,
                        void* face);
bool QueryCollisionStripUnderPoint(unsigned filter, const float* transform, const float* point,
                                   const float* base, const std::byte* record, float* nearest, void* face);
bool QueryInstancePoint(const CollisionQueryInstance& instance, const float* point, void* face,
                        float* distance, unsigned filter, unsigned flags);
bool QueryInstanceSegment(const CollisionQueryInstance& instance, const float* frame, const float* finish,
                          void* face, float* distance, unsigned filter, unsigned flags);
} // namespace nfs::world
