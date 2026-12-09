#pragma once

#include "core/original.h"
#include "game/car/render/car_render_info_lifetime.h"
#include <cstddef>

namespace nfs::render {

struct __attribute__((may_alias)) CarFlareMarker {
    volatile unsigned name;
    unsigned char unk_04[0x2c];
    volatile unsigned direction[3];
    unsigned char unk_3c[4];
    volatile unsigned position[3];
};
static_assert(offsetof(CarFlareMarker, direction) == 0x30);
static_assert(offsetof(CarFlareMarker, position) == 0x40);

struct __attribute__((may_alias)) CarLightFlare {
    car::RenderInfoEffectNode links;
    volatile unsigned name;
    unsigned char unk_0c[4];
    volatile unsigned position[3];
    volatile unsigned positionW;
    volatile unsigned direction[3];
    volatile unsigned char kind;
    volatile unsigned char group;
    unsigned char unk_2e[2];
};
static_assert(sizeof(CarLightFlare) == 0x30);
static_assert(offsetof(CarLightFlare, position) == 0x10);
static_assert(offsetof(CarLightFlare, direction) == 0x20);
static_assert(offsetof(CarLightFlare, kind) == 0x2c);

// A borrowed render-record view. Nodes appended here are owned and released
// by CarRenderInfoResources; this operation neither clears nor replaces them.
struct __attribute__((may_alias)) CarRenderLightFlares {
    unsigned char unk_00[0x88];
    void* volatile unk_88;
    unsigned char unk_8c[0x78];
    car::RenderInfoEffectNode effects;
    unsigned char unk_10c[0xa78];
    volatile car::RenderInfoWord modelSlots[0x17c];
    unsigned char unk_1174[0x4b4];
    volatile int firstModelColumn;

    unsigned Create();
private:
    void Append(const CarFlareMarker* marker, unsigned name, unsigned kind);
};
static_assert(offsetof(CarRenderLightFlares, unk_88) == 0x88);
static_assert(offsetof(CarRenderLightFlares, effects) == 0x104);
static_assert(offsetof(CarRenderLightFlares, modelSlots) == 0xb84);
static_assert(offsetof(CarRenderLightFlares, firstModelColumn) == 0x1628);
static_assert(sizeof(CarRenderLightFlares) == 0x162c);
unsigned NFS_THISCALL CreateCarRenderLightFlares(CarRenderLightFlares* self);

}  // namespace nfs::render
