#pragma once

#include "game/render/scene/xbox360_geometry_shader.h"
#include <cstddef>
#include <cstdint>

namespace nfs::render::xbox360 {
enum ExclusiveRoutingIssue : unsigned { MissingProfileGeometry=1u<<0 };

bool PrepareGeometryOverlay(const char* path);
unsigned GeometryOverlayReadiness();
std::uint64_t GeometryOverlayGeneration();
bool GeometryShaderOverride(unsigned solidKey, unsigned elementIndex,
                            unsigned expectedIndex, unsigned& replacement,
                            bool& hasOverride);
bool GeometryNameOverride(unsigned solidKey, unsigned slot, unsigned expectedKey,
                          unsigned& replacement, bool& hasOverride);
bool GeometryTextureKey(unsigned solidKey, unsigned slot, unsigned baselineKey,
                        unsigned& resolvedKey, bool& hasOverride);
void* ResolveTextureMetadataCopy(unsigned requestedKey,unsigned authoredEffectKey,
                                 const void* source,bool diffuse,
                                 bool fixedTreeRenderOrder,bool glass);
void* RetainGeometryElementCopy(const void* source, std::size_t bytes);
void BeginGeometryPreparation();
void EndGeometryPreparation();
void ReleaseQueuedGeometryCopies();

} // namespace nfs::render::xbox360
