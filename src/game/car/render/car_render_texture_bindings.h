#pragma once

#include "core/original.h"
#include "game/world/vehicles/car_texture_usage.h"
#include <cstddef>

namespace nfs::render {

struct __attribute__((may_alias)) CarTextureBinding {
    volatile unsigned unk_0;
    volatile unsigned nameHash;
    volatile unsigned resolvedHandle;

    void Select(unsigned name);
};
static_assert(sizeof(CarTextureBinding) == 12);

// Borrowed prefix of CarRenderInfo; the two 73-entry skin tables have the
// same layout. This view neither allocates nor releases the render record.
struct __attribute__((may_alias)) CarRenderTextureBindings {
    unsigned char unk_0[0x84];
    void* volatile ride;
    unsigned char unk_88[0x1b4];
    CarTextureBinding primary[73];
    CarTextureBinding secondary[73];
    unsigned char unk_914[0x24c];
    CarTextureBinding extraSkin;
    unsigned char unk_b6c[0xc];
    CarTextureBinding extraSkinCopy;
    unsigned char unk_b84[0x71c];
    world::CarTextureUsageRecord textureUsage;
    volatile unsigned wantedLightFlags;
    volatile unsigned heldLightFlags;

    // Restore the secondary table, then seed its five default overrides.
    void ResetReplacementTextures();
    unsigned SwitchSkin(void* selectedRide);
    unsigned UpdateLightTextures();

private:
    void PublishPrimarySkin();
    void CopyPrimaryToSecondary();
    unsigned PublishSecondarySkin();
    void PublishFixedLights(unsigned first, unsigned second);
};
static_assert(offsetof(CarRenderTextureBindings, ride) == 0x84);
static_assert(offsetof(CarRenderTextureBindings, primary) == 0x23c);
static_assert(offsetof(CarRenderTextureBindings, secondary) == 0x5a8);
static_assert(offsetof(CarRenderTextureBindings, extraSkin) + 4 == 0xb64);
static_assert(offsetof(CarRenderTextureBindings, extraSkinCopy) + 4 == 0xb7c);
static_assert(offsetof(CarRenderTextureBindings, textureUsage) == 0x12a0);
static_assert(offsetof(CarRenderTextureBindings, wantedLightFlags) == 0x1620);
static_assert(offsetof(CarRenderTextureBindings, heldLightFlags) == 0x1624);
static_assert(sizeof(CarRenderTextureBindings) == 0x1628);

void NFS_THISCALL ResetCarRenderReplacementTextures(CarRenderTextureBindings* self);
unsigned NFS_THISCALL SwitchCarRenderSkin(CarRenderTextureBindings* self, void* ride);
unsigned NFS_THISCALL UpdateCarRenderLightTextures(CarRenderTextureBindings* self);

}  // namespace nfs::render
