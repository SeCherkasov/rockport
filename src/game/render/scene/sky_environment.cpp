#include "game/render/device/scene_effect_settings.h"
#include "game/render/scene/sky_environment.h"

#include <cstddef>

#include "game/file/archives/solid_section_registry.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/models/scene_model.h"
#include "game/render/scene/scene_view.h"
#include "game/render/scene/sky_track_textures.h"
#include "game/render/textures/replacement_texture_tables.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
unsigned Hash(const char* text);
}
namespace nfs::world {
void* FindSceneryInfo(void* key);
void* FindSceneryInstance(void* key);
}
namespace nfs::render {
alignas(16) constinit SkyTransform SkyEnvironment::modelTransform_{};

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace {
using SkyColourWeightRow = float[8];
struct SkyColourWeights {
    SkyColourWeightRow rows[5];
    unsigned unk_A0;
};
static_assert(sizeof(SkyColourWeightRow) == 0x20);
static_assert(offsetof(SkyColourWeights, unk_A0) == 0xa0);
static_assert(sizeof(SkyColourWeights) == 0xa4);
}

NFS_COPY_DATA(0x008F9370)
constinit SkyColourWeights NFS_COPY_NAME(skyColourWeights) = {
    {
        {1, 1, 1, 1, 1, 1, 1, 1},
        {1, 1, 1, 1, 1, 1, 0, 1},
        {1, 1, 1, 1, 1, 1, 1, 0},
        {1, 1, 1, 1, 1, 1, 1, 1},
        {1, 1, 1, 1, 1, 1, 1, 1},
    },
    0x28u,
};
NFS_COPY_ALIAS(data_008F9370, skyColourWeights, 0x00);
NFS_COPY_ALIAS(data_008F9374, skyColourWeights, 0x04);
NFS_COPY_ALIAS(data_008F9378, skyColourWeights, 0x08);
NFS_COPY_ALIAS(data_008F937C, skyColourWeights, 0x0c);
NFS_COPY_ALIAS(data_008F9380, skyColourWeights, 0x10);
NFS_COPY_ALIAS(data_008F9384, skyColourWeights, 0x14);
NFS_COPY_ALIAS(data_008F9388, skyColourWeights, 0x18);
NFS_COPY_ALIAS(data_008F938C, skyColourWeights, 0x1c);

constinit SkyTrackTextureSlots skyTrackTextureSlots{};
NFS_COPY_ALIAS(skyTrackTextureSlot0, skyTrackTextureSlots, 0);
NFS_COPY_ALIAS(skyTrackTextureSlot1, skyTrackTextureSlots, 4);
NFS_COPY_ALIAS(skyTrackTextureSlot2, skyTrackTextureSlots, 8);
#endif

void* GetTextureInfo_503400(unsigned key, int warn, int unloaded);
void NFS_THISCALL UnpackRowsWithTranslation_6bef90(const void* self, void* result);

struct __attribute__((may_alias)) SkyModelArguments {
    SceneModel* volatile model;
    void* volatile matrix;
    void* volatile key;
};
struct __attribute__((may_alias)) SkyColourArguments {
    const SceneView* volatile view;
    volatile int index;
    float* volatile first;
    float* volatile second;
    float* volatile third;
    float* volatile fourth;
};
static_assert(sizeof(SkyModelArguments) == 12);
static_assert(sizeof(SkyColourArguments) == 24);

namespace {
struct alignas(16) SkyTextureReplacements {
    unsigned char alignmentPrefix[8];
    ReplacementTextureRecord rows[2];
};
static_assert(offsetof(SkyTextureReplacements, rows) == 8);
static_assert(sizeof(SkyTextureReplacements::rows) == 0x18);

// The resource manager keeps this table's address until the model releases it.
constinit SkyTextureReplacements skyTextureReplacements{
    {}, {{0u, 0u, 0xffffffffu}, {0u, 0u, 0xffffffffu}},
};

template<class T> volatile T& Field(void* storage, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(
        static_cast<unsigned char*>(storage) + offset);
}
template<class T> const volatile T& Field(const void* storage, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<const volatile Aliased*>(
        static_cast<const unsigned char*>(storage) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

void WriteIdentity(void* matrix) {
    Field<unsigned>(matrix, 0x00) = 0x3f800000u;
    Field<unsigned>(matrix, 0x04) = 0;
    Field<unsigned>(matrix, 0x08) = 0;
    Field<unsigned>(matrix, 0x0c) = 0;
    Field<unsigned>(matrix, 0x10) = 0;
    Field<unsigned>(matrix, 0x14) = 0x3f800000u;
    Field<unsigned>(matrix, 0x18) = 0;
    Field<unsigned>(matrix, 0x1c) = 0;
    Field<unsigned>(matrix, 0x20) = 0;
    Field<unsigned>(matrix, 0x24) = 0;
    Field<unsigned>(matrix, 0x28) = 0x3f800000u;
    Field<unsigned>(matrix, 0x2c) = 0;
    Field<unsigned>(matrix, 0x30) = 0;
    Field<unsigned>(matrix, 0x34) = 0;
    Field<unsigned>(matrix, 0x38) = 0;
    Field<unsigned>(matrix, 0x3c) = 0x3f800000u;
}

void ReleaseScenerySlots(void* key) {
    void* const info = world::FindSceneryInfo(key);
    for (unsigned slot = 0; slot < 4; ++slot) {
        auto* const model = Field<SceneModel*>(info, 0x28 + slot * 4);
        if (model != nullptr) model->Release();
    }
}


// Publication plans contain slot addresses, not acquired resources.
struct TexturePublicationBinding {
    void** destination;
    unsigned name;
};

struct TrackTextureBindings {
    TexturePublicationBinding slots[skyTrackTextureCount] = {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
        {reinterpret_cast<void**>(NFS_AT(bss_009829F0)), NFS_AT(rdata_008AF9DC)},
        {reinterpret_cast<void**>(NFS_AT(bss_009829F4)), NFS_AT(rdata_008AF9C8)},
        {reinterpret_cast<void**>(NFS_AT(bss_009829F8)), NFS_AT(rdata_008AF9B4)},
#else
        {&skyTrackTextureSlots.textures[0], NFS_AT(rdata_008AF9DC)},
        {&skyTrackTextureSlots.textures[1], NFS_AT(rdata_008AF9C8)},
        {&skyTrackTextureSlots.textures[2], NFS_AT(rdata_008AF9B4)},
#endif
    };
};

void* TextureNamed(unsigned address) {
    const unsigned hash = str::Hash(reinterpret_cast<const char*>(address));
    return GetTextureInfo_503400(hash, 1, 0);
}

struct SkyTextureHashPair {
    unsigned first;
    unsigned second;
};
static_assert(sizeof(SkyTextureHashPair) == 8);
static_assert(__builtin_offsetof(SkyTextureHashPair, second) == 4);
constexpr unsigned SkyLayerCount = 5;

constinit SkyTextureHashPair defaultTextureHashes{};
constinit SkyTextureHashPair layerTextureHashes[SkyLayerCount]{};

volatile SkyTextureHashPair& DefaultTextureHashes() {
    return defaultTextureHashes;
}

volatile SkyTextureHashPair& LayerTextureHashes(unsigned index) {
    return layerTextureHashes[index];
}

}  // namespace
void LoadSkyModel_6d1cf0() { SkyEnvironment::LoadTrackModel(); }

void SkyEnvironment::LoadTrackModel() {
    if (Global<unsigned char>(NFS_AT(bss_00982BD4)) == 0) {
        SeedTextureHashes();
        Global<unsigned char>(NFS_AT(bss_00982BD4)) = 1;
    }
    const unsigned hash =
        Field<unsigned char>(ShaderRegistry::ReadVolatile(19), 0x40) != 0
            ? 0xed85ba82u : 0xbe43edbbu;
    if (InitializeModel(&SceneModel::Sky(), &ModelTransform(),
                        reinterpret_cast<void*>(hash)) == 0) {
        return;
    }
    if (hash == 0xbe43edbbu) {
        SceneModel::RebindCurrentEntryOwner(&SceneModel::Sky());
    } else {
        ReleaseSceneryModels(reinterpret_cast<void*>(0xed85ba82u));
    }
    PublishTrackTextures();
    Global<unsigned char>(NFS_AT(bss_00982BCC)) = 1;
}

void SkyEnvironment::SeedTextureHashes() {
    if (Global<unsigned char>(NFS_AT(bss_00982BD4)) != 0) return;
    Global<unsigned char>(NFS_AT(bss_00982BD4)) = 1;
    auto& defaults = DefaultTextureHashes();
    defaults.first = str::Hash(reinterpret_cast<const char*>(NFS_AT(rdata_008AEA10)));
    defaults.second = str::Hash(reinterpret_cast<const char*>(NFS_AT(rdata_008AE9FC)));

    struct LayerTextureNames {
        unsigned first;
        unsigned second;
    };
    const LayerTextureNames names[SkyLayerCount] = {
        {NFS_AT(rdata_008AE9E4), NFS_AT(rdata_008AE9FC)},
        {NFS_AT(rdata_008AEA10), NFS_AT(rdata_008AE9FC)},
        {NFS_AT(rdata_008AE9CC), NFS_AT(rdata_008AE9B8)},
        {NFS_AT(rdata_008AE99C), NFS_AT(rdata_008AE97C)},
        {NFS_AT(rdata_008AE964), NFS_AT(rdata_008AE964)},
    };
    // Each hash call is followed by its store, even for repeated names.
    for (unsigned layer = 0; layer != SkyLayerCount; ++layer) {
        auto& hashes = LayerTextureHashes(layer);
        hashes.first = str::Hash(reinterpret_cast<const char*>(names[layer].first));
        hashes.second = str::Hash(reinterpret_cast<const char*>(names[layer].second));
    }
}

void SkyEnvironment::PublishTrackTextures() {
    const TrackTextureBindings bindings;
    for (const auto& binding : bindings.slots) {
        void* const texture = TextureNamed(binding.name);
        // Every lookup callback observes the preceding texture publication.
        *binding.destination = texture;
    }
}

void SkyEnvironment::ClearTrackTextures() {
    const TrackTextureBindings bindings;
    for (const auto& binding : bindings.slots)
        *binding.destination = nullptr;
}

void SkyEnvironment::Reset() {
    SceneModel::Sky().Release();
    WriteIdentity(&ModelTransform());
    ClearTrackTextures();
    Global<unsigned char>(NFS_AT(bss_00982BCC)) = 0;
}

int SkyEnvironment::InitializeModelArguments(SkyModelArguments& arguments) {
    SceneModel* const model = arguments.model;
    if (model->key != 0) return 1;
    void* const key = arguments.key;
    const unsigned solidKey = reinterpret_cast<unsigned>(key);
    if (file::SolidSectionRegistry::Find(solidKey, nullptr) == nullptr) return 0;
    model->Initialize(solidKey);
    // 6C0AE5 captures this cell after the model's resource lookup callbacks.
    void* const matrix = arguments.matrix;
    WriteIdentity(matrix);
    void* const instance = world::FindSceneryInstance(key);
    if (instance != nullptr) {
        UnpackRowsWithTranslation_6bef90(instance, matrix);
        ReleaseScenerySlots(key);
    }
    return 1;
}

int SkyEnvironment::InitializeModel(SceneModel* model, void* matrix, void* key) {
    SkyModelArguments arguments{model, matrix, key};
    return InitializeModelArguments(arguments);
}

void SkyEnvironment::ReleaseSceneryModels(void* key) {
    if (world::FindSceneryInstance(key) != nullptr) ReleaseScenerySlots(key);
}

void SkyEnvironment::SelectTextures(int index) {
    const auto& defaults = DefaultTextureHashes();
    const unsigned secondHash = defaults.second;
    const unsigned firstHash = defaults.first;
    auto* const rows = skyTextureReplacements.rows;
    volatile auto& firstRow = rows[0];
    volatile auto& secondRow = rows[1];
    const unsigned previousFirst = firstRow.replacementKey;
    secondRow.originalKey = secondHash;
    firstRow.originalKey = firstHash;
    const auto& hashes = LayerTextureHashes(static_cast<unsigned>(index));
    const unsigned first = hashes.first;
    if (first != previousFirst) firstRow.replacementKey = first;
    const unsigned second = hashes.second;
    if (second != secondRow.replacementKey) secondRow.replacementKey = second;
    firstRow.textureAddress = 0xffffffffu;
    secondRow.textureAddress = 0xffffffffu;
    SceneModel::Sky().AttachReplacementTextureTable(rows, 2);
}

void SkyEnvironment::BlendColourArguments(SkyColourArguments& arguments) {
    const SceneView* const view = arguments.view;
    long double fraction = Global<float>(NFS_AT(sharedFloatZero));
    void* const attached = view->unknown68;
    long double rest = Global<float>(NFS_AT(sharedUnitAndBaseInterface));
    if (attached != nullptr) {
        fraction = Field<float>(attached, 0x290);
        rest = static_cast<long double>(Global<float>(NFS_AT(sharedUnitAndBaseInterface))) - fraction;
    }
    if (static_cast<volatile float&>(::nfs::render::SceneBlendOverride()) >
            Global<float>(NFS_AT(sharedFloatZero))) {
        fraction = static_cast<volatile float&>(::nfs::render::SceneBlendOverride());
        rest = static_cast<long double>(Global<float>(NFS_AT(sharedUnitAndBaseInterface))) - fraction;
    }
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    const unsigned weights = NFS_AT(data_008F9370);
#else
    const unsigned weights = NFS_ADDR(skyColourWeights);
#endif
    const unsigned row = weights + static_cast<unsigned>(arguments.index) * 0x20u;

    // Keep the two weights extended. Each sink can alias later table words
    // or the compatibility entry's cells: these captures follow 6C0E14..71.
    float* const first = arguments.first;
    const long double firstRest = rest * Global<float>(row + 4);
    float* const second = arguments.second;
    const long double firstFraction = fraction * Global<float>(row);
    Field<float>(first, 0) = firstRest + firstFraction;

    float* const third = arguments.third;
    const long double secondRest = rest * Global<float>(row + 12);
    const long double secondFraction = fraction * Global<float>(row + 8);
    Field<float>(second, 0) = secondRest + secondFraction;

    float* const fourth = arguments.fourth;
    const long double thirdRest = rest * Global<float>(row + 20);
    const long double thirdFraction = fraction * Global<float>(row + 16);
    Field<float>(third, 0) = thirdRest + thirdFraction;

    const long double fourthRest = rest * Global<float>(row + 28);
    const long double fourthFraction = fraction * Global<float>(row + 24);
    Field<float>(fourth, 0) = fourthRest + fourthFraction;
}

void SkyEnvironment::BlendColour(const SceneView* view, int index, float* first,
                                float* second, float* third, float* fourth) {
    SkyColourArguments arguments{view, index, first, second, third, fourth};
    BlendColourArguments(arguments);
}

struct SkyEnvironmentEntries {
    __attribute__((used, noinline)) static int Initialize(SkyModelArguments& arguments) {
        return SkyEnvironment::InitializeModelArguments(arguments);
    }
    __attribute__((used, noinline)) static void Blend(SkyColourArguments& arguments) {
        SkyEnvironment::BlendColourArguments(arguments);
    }
};

void SeedSkyHashes_6c0b60() { SkyEnvironment::SeedTextureHashes(); }
void ResetSkyState_6c0c70() { SkyEnvironment::Reset(); }
void ReleaseSkyScenery_6c0c30(void* key) { SkyEnvironment::ReleaseSceneryModels(key); }
void SelectSkyTextures_6c0d50(int index) { SkyEnvironment::SelectTextures(index); }

__attribute__((naked, noinline)) int InitSkyModel_6c0ab0(
        [[maybe_unused]] void* model, [[maybe_unused]] void* matrix,
        [[maybe_unused]] void* key) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&SkyEnvironmentEntries::Initialize));
}
}  // namespace nfs::render

namespace nfs::math {
__attribute__((naked, noinline)) void BlendTableRow(
        [[maybe_unused]] const void* view, [[maybe_unused]] int index,
        [[maybe_unused]] float* first, [[maybe_unused]] float* second,
        [[maybe_unused]] float* third, [[maybe_unused]] float* fourth) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&::nfs::render::SkyEnvironmentEntries::Blend));
}
}  // namespace nfs::math

NFS_BIND_CODE(0x006c0ab0, nfs::render::InitSkyModel_6c0ab0);
NFS_DIAGNOSTIC_CODE(0x006c0ab0, nfs::render::InitSkyModel_6c0ab0);
NFS_BIND_CODE(0x006c0b60, nfs::render::SeedSkyHashes_6c0b60);
NFS_DIAGNOSTIC_CODE(0x006c0b60, nfs::render::SeedSkyHashes_6c0b60);
NFS_BIND_CODE(0x006c0c30, nfs::render::ReleaseSkyScenery_6c0c30);
NFS_DIAGNOSTIC_CODE(0x006c0c30, nfs::render::ReleaseSkyScenery_6c0c30);
NFS_BIND_CODE(0x006c0c70, nfs::render::ResetSkyState_6c0c70);
NFS_DIAGNOSTIC_CODE(0x006c0c70, nfs::render::ResetSkyState_6c0c70);
NFS_BIND_CODE(0x006c0d50, nfs::render::SelectSkyTextures_6c0d50);
NFS_DIAGNOSTIC_CODE(0x006c0d50, nfs::render::SelectSkyTextures_6c0d50);
NFS_BIND_CODE(0x006c0dc0, nfs::math::BlendTableRow);
NFS_DIAGNOSTIC_CODE(0x006c0dc0, nfs::math::BlendTableRow);

NFS_BIND_CODE(0x006d1cf0, nfs::render::LoadSkyModel_6d1cf0);
NFS_DIAGNOSTIC_CODE(0x006d1cf0, nfs::render::LoadSkyModel_6d1cf0);
