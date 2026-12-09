#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::world {

// Observed prefix used by AllocateSkinLayers (0x00753060),
// LoadAllTexturesFromPack (0x0075B7A0), and
// LoadedAllTexturesFromPackCallback (0x00759A20). This is not a full
// allocation size or a statement about any following storage.
struct SkinLayerPrefix {
    SkinLayerPrefix* next;
    SkinLayerPrefix* previous;
    uint32_t texture_key;
    uint16_t reference_count;
    uint8_t state_0e;
    uint8_t field_0f;
};

static_assert(offsetof(SkinLayerPrefix, next) == 0x00);
static_assert(offsetof(SkinLayerPrefix, previous) == 0x04);
static_assert(offsetof(SkinLayerPrefix, texture_key) == 0x08);
static_assert(offsetof(SkinLayerPrefix, reference_count) == 0x0c);
static_assert(offsetof(SkinLayerPrefix, state_0e) == 0x0e);
static_assert(offsetof(SkinLayerPrefix, field_0f) == 0x0f);

}  // namespace nfs::world
