#include "game/car/parts/car_part_texture_names.h"
#include "game/car/render/car_render_texture_bindings.h"
#include "core/hook.h"
#include "game/string/string.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::render {
namespace {

static_assert(offsetof(CarRenderTextureBindings, secondary) +
              offsetof(CarTextureBinding, nameHash) == 0x5ac);
static_assert(offsetof(CarRenderTextureBindings, secondary) +
              4 * sizeof(CarTextureBinding) +
              offsetof(CarTextureBinding, resolvedHandle) == 0x5e0);
static_assert(offsetof(CarRenderTextureBindings, textureUsage) +
              offsetof(world::CarTextureUsageRecord, skinCopy) == 0x15c8);
static_assert(offsetof(world::CarTextureUsageRecord, skin) == 0x320);
static_assert(offsetof(world::CarTextureUsageRecord, skinSecondary) == 0x324);
static_assert(offsetof(world::CarTextureUsageRecord, skinCopy) == 0x328);
static_assert(offsetof(world::CarTextureUsageRecord, wheelOverride) == 0x32c);
static_assert(offsetof(world::CarTextureUsageRecord, spinnerOverride) == 0x330);
static_assert(offsetof(world::CarTextureUsageRecord, skinName) == 0x334);
static_assert(offsetof(world::CarTextureUsageRecord, roof) == 0x338);

template <class T> T* Held(T* value) {
    asm volatile("" : "+r"(value) :: "memory");
    return value;
}

}  // namespace

void CarTextureBinding::Select(unsigned name) {
    if (nameHash != name) {
        nameHash = name;
        resolvedHandle = 0xffffffffu;
    }
}

void CarRenderTextureBindings::PublishPrimarySkin() {
    primary[0].Select(textureUsage.skin);
    primary[1].Select(textureUsage.skinSecondary);
    primary[6].Select(textureUsage.wheelOverride);
    primary[7].Select(textureUsage.spinnerOverride);
    primary[8].Select(textureUsage.skinName);
    primary[9].Select(textureUsage.roof);
    // These are distinct native loads, not a shared snapshot: a selected
    // binding may alias the source word in the borrowed render record.
    primary[2].Select(textureUsage.skinCopy);
    primary[3].Select(textureUsage.skinCopy);
    primary[4].Select(textureUsage.skinCopy);
}

void CarRenderTextureBindings::CopyPrimaryToSecondary() {
    void* destination = secondary;
    const void* source = primary;
    unsigned count = 0xdb;
    // Preserve the original forward word copy including its exact extent.
    asm volatile("rep movsl"
                 : "+D"(destination), "+S"(source), "+c"(count)
                 : : "memory", "cc");
}

void CarRenderTextureBindings::ResetReplacementTextures() {
    auto* const owner = Held(this);
    owner->CopyPrimaryToSecondary();
    const char* const carbon = reinterpret_cast<const char*>(NFS_AT(carbonFibreMaterialName));
    owner->secondary[0].Select(str::Hash(carbon));
    // Preserve the two distinct native skin source loads.
    owner->secondary[1].Select(owner->textureUsage.skinCopy);
    owner->secondary[2].Select(owner->textureUsage.skinCopy);
    owner->secondary[3].Select(str::Hash(carbon));
    owner->secondary[4].Select(str::Hash(carbon));
}

unsigned CarRenderTextureBindings::PublishSecondarySkin() {
    const char* const carbon = reinterpret_cast<const char*>(NFS_AT(carbonFibreMaterialName));
    secondary[0].Select(str::Hash(carbon));
    secondary[1].Select(textureUsage.skinCopy);
    secondary[2].Select(textureUsage.skinCopy);
    secondary[3].Select(str::Hash(carbon));
    secondary[4].Select(str::Hash(carbon));
    extraSkin.Select(textureUsage.skinCopy);
    const unsigned last = textureUsage.skinCopy;
    extraSkinCopy.Select(last);
    return last;
}

unsigned CarRenderTextureBindings::SwitchSkin(void* selectedRide) {
    auto* const owner = Held(this);
    owner->ride = selectedRide;
    world::CarTextureUsage::BuildForRide(&owner->textureUsage, selectedRide, 0);
    owner->PublishPrimarySkin();
    owner->CopyPrimaryToSecondary();
    return owner->PublishSecondarySkin();
}

void CarRenderTextureBindings::PublishFixedLights(unsigned first, unsigned second) {
    primary[27].Select(first);
    primary[28].Select(first);
    primary[32].Select(second);
    primary[33].Select(second);
    primary[37].Select(first);
    primary[38].Select(first);
    primary[42].Select(second);
    primary[43].Select(second);
    secondary[27].Select(first);
    secondary[28].Select(first);
    secondary[32].Select(second);
    secondary[33].Select(second);
    secondary[37].Select(first);
    secondary[38].Select(first);
    secondary[42].Select(second);
    secondary[43].Select(second);
}

unsigned CarRenderTextureBindings::UpdateLightTextures() {
    const unsigned first = textureUsage.headlight[1];
    const unsigned second = textureUsage.headlight[4];
    PublishFixedLights(first, second);
    const unsigned held = heldLightFlags;
    // Native tests the low BYTE afresh only when the corresponding held
    // bit is clear; no callback or extra policy belongs to this decision.
    const auto& wanted = *reinterpret_cast<const volatile unsigned char*>(&wantedLightFlags);
    unsigned left = !(held & 8u) && (wanted & 8u) ? 1u : 0u;
    unsigned right = !(held & 16u) && (wanted & 16u) ? 1u : 0u;
    const unsigned centre = !(held & 32u) && (wanted & 32u) ? 1u : 0u;
    if (*reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009B0930)) != 0) {
        left = 1;
        right = 1;
    }
    // Six native source loads precede every selected-light publication.
    const unsigned lowLeft = textureUsage.brakelight[left];
    const unsigned highLeft = textureUsage.brakelight[3 + left];
    const unsigned lowRight = textureUsage.brakelight[right];
    const unsigned lowCentre = textureUsage.brakelight[centre];
    const unsigned highRight = textureUsage.brakelight[3 + right];
    const unsigned highCentre = textureUsage.brakelight[3 + centre];
    primary[29].Select(lowLeft);
    primary[30].Select(lowRight);
    primary[31].Select(lowCentre);
    primary[34].Select(highLeft);
    primary[35].Select(highRight);
    primary[36].Select(highCentre);
    primary[39].Select(lowLeft);
    primary[40].Select(lowRight);
    primary[41].Select(lowCentre);
    primary[44].Select(highLeft);
    primary[45].Select(highRight);
    primary[46].Select(highCentre);
    return 0xffffffffu;
}

void NFS_THISCALL ResetCarRenderReplacementTextures(CarRenderTextureBindings* self) {
    self->ResetReplacementTextures();
}

unsigned NFS_THISCALL SwitchCarRenderSkin(CarRenderTextureBindings* self, void* ride) {
    return self->SwitchSkin(ride);
}
unsigned NFS_THISCALL UpdateCarRenderLightTextures(CarRenderTextureBindings* self) {
    return self->UpdateLightTextures();
}

}  // namespace nfs::render

NFS_BIND_CODE(0x00737d70, nfs::render::ResetCarRenderReplacementTextures);
NFS_DIAGNOSTIC_CODE(0x00737d70, nfs::render::ResetCarRenderReplacementTextures);
NFS_BIND_CODE(0x00755e60, nfs::render::SwitchCarRenderSkin);
NFS_DIAGNOSTIC_CODE(0x00755e60, nfs::render::SwitchCarRenderSkin);
NFS_BIND_CODE(0x00737e30, nfs::render::UpdateCarRenderLightTextures);
NFS_DIAGNOSTIC_CODE(0x00737e30, nfs::render::UpdateCarRenderLightTextures);
