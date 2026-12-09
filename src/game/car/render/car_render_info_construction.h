#pragma once
#include "core/original.h"
#include "game/car/render/car_render_info_lifetime.h"
#include "game/car/render/car_render_texture_bindings.h"
#include <cstddef>

namespace nfs::car {
struct CarRenderInfoBuild;
// Borrowed 0x17E0-byte render record; ownership stays with its factory.
// Construction and destruction share the existing resource/table views.
struct __attribute__((may_alias)) CarRenderInfoConstruction {
    volatile unsigned unk_00;
    unsigned char unk_04[0xc];
    volatile unsigned unk_10[3];
    unsigned char unk_1c[4];
    volatile unsigned unk_20[3];
    unsigned char unk_2c[4];
    volatile unsigned unk_30[3];
    unsigned char unk_3c[4];
    void* volatile auxiliary;
    volatile unsigned unk_44;
    unsigned char worldPosition[0x3c];
    void* volatile ride;
    void* volatile carType;
    volatile unsigned short unk_8c;
    unsigned char unk_8e[0x32];
    volatile float modelPivot[3];
    unsigned char unk_cc[4];
    void* volatile shadowTexture;
    void* volatile shadowMask;
    void* volatile paintMaterial;
    void* volatile carbonMaterial;
    void* volatile rimMaterial;
    void* volatile decalMaterial;
    volatile unsigned unk_e8;
    volatile unsigned unk_ec;
    volatile unsigned unk_f0;
    unsigned char unk_f4[4];
    volatile unsigned unk_f8;
    unsigned char unk_fc[8];
    RenderInfoEffectNode effects;
    volatile float phase;
    unsigned char unk_110[0x10];
    volatile unsigned unk_120;
    volatile unsigned unk_124;
    volatile unsigned unk_128;
    volatile unsigned unk_12c;
    volatile unsigned unk_130[4];
    volatile unsigned unk_140[4];
    volatile float frontRadius;
    volatile float rearRadius;
    volatile unsigned char unk_158;
    unsigned char unk_159[3];
    RenderInfoEffectNode partLists[28];
    render::CarTextureBinding primary[73];
    render::CarTextureBinding secondary[73];
    render::CarTextureBinding spare[48];
    render::CarTextureBinding extraA[2];
    render::CarTextureBinding extraB[2];
    volatile RenderInfoWord modelSlots[380];
    unsigned char unk_1174[0x12c];
    world::CarTextureUsageRecord textureUsage;
    volatile unsigned wantedLights;
    volatile unsigned heldLights;
    volatile int firstModelColumn;
    volatile int lastModelColumn;
    volatile unsigned unk_1630;
    unsigned char unk_1634[0xc];
    unsigned char partCuller[0x160];
    volatile unsigned unk_17a0;
    volatile unsigned unk_17a4;
    volatile unsigned sphereRadiusBits;
    attrib::CollectionHandle attributes;
    volatile unsigned char unk_17c0;
    unsigned char unk_17c1[3];
    volatile unsigned unk_17c4;
    volatile unsigned unk_17c8;
    volatile unsigned char unk_17cc;
    volatile unsigned char unk_17cd;
    volatile unsigned char unk_17ce;
    volatile unsigned char unk_17cf;
    volatile unsigned char signedLayout;
    unsigned char unk_17d1[0xf];

    void* Initialize(void* volatile* incomingRide);
private:
    void InitializeMembers(CarRenderInfoBuild&);
    void BindRideAttributes(CarRenderInfoBuild&);
    void SnapshotGeometry(CarRenderInfoBuild&);
    void BindTextureTables(CarRenderInfoBuild&);
    void PrepareShadows(CarRenderInfoBuild&);
    void InitializePartGeometry(CarRenderInfoBuild&);
    void FilterModelLevels(CarRenderInfoBuild&);
    void ResolveMaterials(CarRenderInfoBuild&);
    void ResolveWheelRadii(CarRenderInfoBuild&);
    void ReloadSpecialMatrices();
    void CreateDamageAttachment(CarRenderInfoBuild&);
    void BindWindowVariants();
    volatile unsigned& TextureWord(unsigned byteOffset);
    static void Build(void*);
    static void ReleaseOne(void*);
    static void FinishRemaining(void*);
};
static_assert(offsetof(CarRenderInfoConstruction, worldPosition) == 0x48);
static_assert(offsetof(CarRenderInfoConstruction, ride) == 0x84);
static_assert(offsetof(CarRenderInfoConstruction, modelPivot) == 0xc0);
static_assert(offsetof(CarRenderInfoConstruction, effects) == 0x104);
static_assert(offsetof(CarRenderInfoConstruction, partLists) == 0x15c);
static_assert(offsetof(CarRenderInfoConstruction, primary) == 0x23c);
static_assert(offsetof(CarRenderInfoConstruction, spare) == 0x914);
static_assert(offsetof(CarRenderInfoConstruction, extraA) == 0xb54);
static_assert(offsetof(CarRenderInfoConstruction, modelSlots) == 0xb84);
static_assert(offsetof(CarRenderInfoConstruction, textureUsage) == 0x12a0);
static_assert(offsetof(CarRenderInfoConstruction, firstModelColumn) == 0x1628);
static_assert(offsetof(CarRenderInfoConstruction, partCuller) == 0x1640);
static_assert(offsetof(CarRenderInfoConstruction, attributes) == 0x17ac);
static_assert(offsetof(CarRenderInfoConstruction, signedLayout) == 0x17d0);
static_assert(sizeof(CarRenderInfoConstruction) == 0x17e0);
void* NFS_THISCALL ConstructCarRenderInfo(CarRenderInfoConstruction*, void* ride);
} // namespace nfs::car
