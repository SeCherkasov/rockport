#include "game/race/parameters/collection_geometry.h"
#include "game/race/events/route_math.h"
#include "core/original.h"
#include <bit>
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void TransformVector_401670(const void* vector, const void* matrix, void* out);
void TurnRowsAboutSecondAxis(const void* source, float turns, void* result);
}

namespace nfs::race {
namespace {
const void* Attribute(attrib::CollectionHandle& handle, unsigned key,
                      unsigned width) {
    if (const void* value = attrib::GetValuePtr(&handle, key, 0)) {
        return value;
    }
    return attrib::DefaultValuePtr(width);
}
struct __attribute__((may_alias)) PositionWords {
    unsigned first;
    float second;
    unsigned third;
};
static_assert(sizeof(PositionWords) == 12);
static_assert(offsetof(PositionWords, first) == 0);
static_assert(offsetof(PositionWords, second) == 4);
static_assert(offsetof(PositionWords, third) == 8);
}

void* CollectionGeometry::RemapPosition(attrib::CollectionHandle& handle,
                                       void* destination) {
    const auto* source = static_cast<const PositionWords*>(
        Attribute(handle, 0x9f743a0eu, 12));
    RemapRoutePosition(source, destination);
    return destination;
}

void CollectionGeometry::HeadingFromRotationEncoded(
    attrib::CollectionHandle& handle, void* out, unsigned biasBits) {
    const auto* rotation = static_cast<const float*>(
        Attribute(handle, 0x5a6a57c6u, 4));
    const auto* scale = reinterpret_cast<const float*>(NFS_AT(rdata_008A3874));
    const float turns = RouteHeadingTurns(std::bit_cast<float>(biasBits), *rotation, *scale);
    float matrix[16] = {1.0f, 0.0f, 0.0f, 0.0f,
                        0.0f, 1.0f, 0.0f, 0.0f,
                        0.0f, 0.0f, 1.0f, 0.0f,
                        0.0f, 0.0f, 0.0f, 1.0f};
    float vector[3] = {0.0f, 0.0f, 1.0f};
    ::nfs::math::TurnRowsAboutSecondAxis(matrix, turns, matrix);
    ::nfs::math::TransformVector_401670(vector, matrix, vector);
    __builtin_memcpy(out, vector, 12);
}

}  // namespace nfs::race
