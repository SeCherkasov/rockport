#pragma once

#include <array>

namespace nfs::render {

// Borrowed texture/platform pointers inside this snapshot stay owned by the
// source pack. Keep the copy and source alive through queued draw consumption.
struct XboxTextureRecordCopy {
    alignas(4) std::array<unsigned char, 0x7c> bytes;
};
static_assert(sizeof(XboxTextureRecordCopy) == 0x7c);
struct XboxTextureMetadataInput {
    unsigned requestedKey;
    unsigned authoredEffectKey;
    bool diffuse;
    bool fixedTreeRenderOrder;
    bool glass;
};

// Pure CPU producer; caller selects Xbox and owns stable per-frame storage.
// Returns false only for a missing source. Never writes the source record.
bool BuildXboxTextureMetadata(const XboxTextureMetadataInput&, const void* source,
                             XboxTextureRecordCopy& output);

} // namespace nfs::render
