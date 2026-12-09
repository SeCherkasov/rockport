#include "game/render/shaders/shader_types.h"
#include "game/render/lighting/xbox360_shadow.h"
#include "game/render/scene/default_alpha_material.h"
#include "game/render/lighting/light_material.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/scene/frustum.h"
#include "game/render/scene/scene_view.h"
#include "game/render/passes/effect_draw_queue.h"
#include "game/render/scene/model_renderer.h"
#include "game/render/scene/model_render_arguments.h"
#include "game/render/scene/preparation_timings.h"
#include "game/render/scene/xbox360_geometry_overlay.h"
#include "game/render/scene/xbox360_geometry_shader.h"
#include "game/render/textures/profile_textures.h"
#include "game/render/textures/xbox360_texture_metadata.h"
#include "game/render/shaders/xbox360_exclusive.h"
#include "game/render/profiles/graphics_profile_runtime.h"
#include "platform/render/native.h"
#include "platform/runtime_cleanup.h"
#include "game/file/archives/archive_resource_storage.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/models/scene_model.h"
#include "game/string/string.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>
#include <cstdint>
#include <limits>

namespace nfs::render {
void* NFS_STDCALL MatrixMultiply_7e7d5e(void*, const void*, const void*);
void NFS_THISCALL Split_4fb8f0(void*, void*, void*);
}
namespace nfs::math {
void TransformBoundsInPlace(const void*, void*, void*);
}
namespace nfs::world {
void Spin_73d3c0(void*, void*, void*);
}

namespace nfs::render {
namespace {
template<class T> volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(
        static_cast<unsigned char*>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

unsigned InitializeDefaultAlphaTextureHash() {
    const unsigned key = str::Hash(reinterpret_cast<const char*>(NFS_AT(defaultAlphaMaterial, 0x4)));
    Global<unsigned>(NFS_AT(bss_00982D40)) = key;
    return key;
}

// These are views over resource records, not owners of the packed image.
struct __attribute__((may_alias)) RenderElement {
    unsigned volatile firstCorner[3];
    unsigned volatile secondCorner[3];
    unsigned char volatile textureSlots[5];
    unsigned char volatile lightmapSlot;
    unsigned char unknown1e[0x12];
    unsigned volatile shaderIndex;
    void* volatile material;
    unsigned char volatile flags;
    unsigned char unknown39[0x2f];
};
struct __attribute__((may_alias)) GeometryElements {
    unsigned char unknown00[0x10];
    int volatile count;
    RenderElement* volatile elements;
    unsigned char unknown18[0x10];
    void* volatile mesh;
};
static_assert(offsetof(RenderElement, textureSlots) == 0x18);
static_assert(offsetof(RenderElement, lightmapSlot) == 0x1d);
static_assert(offsetof(RenderElement, shaderIndex) == 0x30);
static_assert(offsetof(RenderElement, material) == 0x34);
static_assert(offsetof(RenderElement, flags) == 0x38);
static_assert(sizeof(RenderElement) == 0x68);
static_assert(offsetof(GeometryElements, count) == 0x10);
static_assert(offsetof(GeometryElements, elements) == 0x14);
static_assert(offsetof(GeometryElements, mesh) == 0x28);
constexpr auto kMaxAddress = std::numeric_limits<std::uintptr_t>::max();
constexpr unsigned kSkipElementCull = 4;
constexpr unsigned kOverrideMaterial = 0x20000;
constexpr int kReplacementCapacity = 0x200 / sizeof(void*);
struct PreparedArgumentsCall { void* view; ModelRenderArguments* arguments; };

bool IsModelEnabled(unsigned key) {
    if (key == 0x90f70174u) return false;
    if (key == 0xed85ba82u)
        return At<unsigned char>(ShaderRegistry::ReadVolatile(19), 0x40) != 0;
    if (key == 0xbe43edbbu)
        return At<unsigned char>(ShaderRegistry::ReadVolatile(19), 0x40) == 0;
    return true;
}

bool TransformAndTestBounds(float* first, float* second, void* transform) {
    float carried[16];
    MatrixMultiply_7e7d5e(carried, transform,
                        Global<const void*>(NFS_AT(bss_00982D04)));
    math::TransformBoundsInPlace(carried, first, second);
    return static_cast<unsigned char>(Frustum::SweepSharedBox(first, second)) != 0;
}

bool IsSolidVisible(void* solid, void* transform) {
    if (Global<int>(NFS_AT(bss_00982B38)) == 0) return true;
    float first[3];
    float second[3];
    Split_4fb8f0(solid, first, second);
    return TransformAndTestBounds(first, second, transform);
}

bool IsElementVisible(void* view, RenderElement* element, void* transform,
                      unsigned skipCull) {
    if (skipCull == 0 && (element->flags & 1) == 0 &&
        static_cast<::nfs::render::SceneView*>(view)->ClassifyBounds(element, reinterpret_cast<unsigned char*>(element) + 0xc, transform) == 0) return false;
    if (Global<int>(NFS_AT(bss_00982B38)) == 0) return true;
    float first[3];
    float second[3];
    // Native 0x006DAB27 copies bits, without an x87 load/rounding step.
    StoreWord<unsigned>(first, 0, element->firstCorner[0]);
    StoreWord<unsigned>(first, 4, element->firstCorner[1]);
    StoreWord<unsigned>(first, 8, element->firstCorner[2]);
    StoreWord<unsigned>(second, 0, element->secondCorner[0]);
    StoreWord<unsigned>(second, 4, element->secondCorner[1]);
    StoreWord<unsigned>(second, 8, element->secondCorner[2]);
    return TransformAndTestBounds(first, second, transform);
}

void* SelectMaterial(void* material, const volatile unsigned& flags) {
    const int* const modePointer = Global<const int*>(NFS_AT(bss_00982A20));
    if (modePointer == nullptr) return nullptr;
    const int mode = *modePointer;
    if (mode != 0) {
        if (mode == 4) {
            if (At<int>(material, 4) == 4)
                material = ShaderRegistry::ReadVolatile(23);
            if (material == nullptr) return nullptr;
        }
        const int kind = At<int>(material, 4);
        if (kind == 0 || (mode == 4 && kind == 5))
            material = ShaderRegistry::ReadVolatile(8);
        else if (kind == 3 || kind == 1)
            material = ShaderRegistry::ReadVolatile(30);
    }
    if (material != nullptr && (flags & kOverrideMaterial) != 0) {
        const int kind = At<int>(material, 4);
        if (kind == 0 || kind == 8)
            material = ShaderRegistry::ReadVolatile(22);
    }
    return material;
}

void* Device() { return Global<void*>(NFS_AT(bss_00982BDC)); }

bool ResolveTextures(void* solid, unsigned solidKey, const RenderElement& element,
                     void** textures, unsigned* authoredKeys) {
    void* const table = At<void*>(solid, 0x2c);
    if (table == nullptr) return false;
    const auto address = reinterpret_cast<std::uintptr_t>(table);
    const bool profileTextures = ProfileTexturesActive();
    void* const fallback = profileTextures ? *::nfs::OpaqueAt<void*>(
        NFS_ADDR(::nfs::file::DefaultTextureEntrySlot())) : nullptr;
    for (unsigned slot = 0; slot < 5; ++slot) {
        const unsigned offset = element.textureSlots[slot] * 8u + 4u;
        if (address > kMaxAddress - offset - (sizeof(void*) - 1u)) return false;
    }
    for (unsigned slot = 0; slot < 5; ++slot) {
        const unsigned offset = element.textureSlots[slot] * 8u;
        void* const baseline = At<void*>(table, offset + 4u);
        textures[slot] = baseline;
        const unsigned tableKey=At<unsigned>(table,offset);
        unsigned nameKey=tableKey;
        bool hasNameOverride=false;
        if(profileTextures && !xbox360::GeometryTextureKey(solidKey,
             element.textureSlots[slot],tableKey,nameKey,hasNameOverride)) {
            profiles::FailGraphicsProfileRuntime(Device(),"Xbox texture name baseline mismatch");
            return false;
        }
        if (!profileTextures) continue;
        // Model replacement tables can select a different texture while the
        // solid's slot key stays unchanged (notably sky layers).
        const unsigned key = hasNameOverride ? nameKey :
            (baseline != nullptr && baseline != fallback
                ? At<unsigned>(baseline, 0x24u) : tableKey);
        // The source selector and metadata patches see the authored record's
        // key before profile texture aliasing, while the table key above is
        // still used to validate a Names override.
        if(authoredKeys) authoredKeys[slot]=key;
        textures[slot] = ResolveProfileTexture(key, baseline);
    }
    return true;
}

bool ResolveLightmap(void* solid, unsigned char slot, void*& lightmap) {
    if (slot == 0xff) {
        lightmap = LightMaterial::Default();
        return true;
    }
    void* const table = At<void*>(solid, 0x3c);
    const auto address = reinterpret_cast<std::uintptr_t>(table);
    const unsigned offset = slot * 8u + 4u;
    if (table == nullptr || address > kMaxAddress - offset - (sizeof(void*) - 1u))
        return false;
    lightmap = At<void*>(table, offset);
    return true;
}

constexpr unsigned kOverflowBucket = 7;
using MaterialHistogram = unsigned[kOverflowBucket + 1];
static_assert(sizeof(MaterialHistogram) == 0x20);

constinit MaterialHistogram gEmittedElements = {};
constinit MaterialHistogram gMaterialRuns = {};

MaterialHistogram& EmittedElementHistogram() {
    return gEmittedElements;
}

MaterialHistogram& MaterialRunHistogram() {
    return gMaterialRuns;
}

void CountInHistogram(MaterialHistogram& histogram, unsigned count) {
    if (count < kOverflowBucket) {
        ++::nfs::Opaque(&histogram[0])[count];
    } else {
        volatile unsigned& overflow = histogram[kOverflowBucket];
        overflow = overflow + 1u;
    }
}

struct MaterialRuns {
    unsigned emitted = 0;
    unsigned runs = 0;
    int previousKind = -1;

    void Count(void* material) {
        ++emitted;
        const int kind = At<int>(material, 4);
        if (kind != previousKind) {
            ++runs;
            previousKind = kind;
        }
    }
    void Publish() const {
        Global<unsigned>(NFS_AT(bss_00982B90)) += emitted;
        Global<unsigned>(NFS_AT(bss_00982B98)) += runs;
        if (emitted > 0) ++Global<unsigned>(NFS_AT(bss_00982B94));
        CountInHistogram(EmittedElementHistogram(), emitted);
        CountInHistogram(MaterialRunHistogram(), runs);
    }
};

// Borrowed resources resolved for one draw record; no lifetime is acquired.
struct ElementResources {
    void* material;
    void* textures[5];
    void* lightmap;
};

enum class ElementResourceResult {
    Unavailable,
    ResetTransform,
    Ready,
};

ElementResourceResult ResolveElementResources(void* solid,
    unsigned solidKey,const RenderElement& element, void* material,
    const volatile unsigned& flags, ElementResources& resources,
    unsigned* authoredKeys) {
    material = SelectMaterial(material, flags);
    if (material == nullptr) return ElementResourceResult::Unavailable;
    if (!ResolveTextures(solid,solidKey,element,resources.textures,authoredKeys))
        return ElementResourceResult::Unavailable;
    const bool missing = resources.textures[3] == nullptr ||
                         resources.textures[2] == nullptr ||
                         resources.textures[1] == nullptr ||
                         resources.textures[4] == nullptr ||
                         resources.textures[0] == nullptr;
    if (missing || At<void*>(material, 0x10) == nullptr) {
        if (At<int>(material, 4) != 5)
            return ElementResourceResult::ResetTransform;
        material = ShaderRegistry::ReadVolatile(0);
    }
    if (material == nullptr || resources.textures[0] == nullptr ||
        At<int>(resources.textures[0], 0x24) == Global<int>(NFS_AT(bss_00982D40)))
        return ElementResourceResult::ResetTransform;
    if (!ResolveLightmap(solid, element.lightmapSlot, resources.lightmap))
        return ElementResourceResult::Unavailable;
    resources.material = material;
    return ElementResourceResult::Ready;
}

struct ProfileGeometrySelection {
    bool active=false;
    bool hasGeometryOverride=false;
    bool needsElementCopy=false;
    bool glassAssignment=false;
    unsigned shaderIndex=0;
    unsigned authoredEffectKey=0;
    unsigned authoredKeys[5]{};
    void* sourceShader=nullptr;
};

bool SelectProfileGeometry(void* solid,unsigned solidKey,RenderElement* element,
                           unsigned elementIndex,
                           void* originalShader,ProfileGeometrySelection& output) {
    if(platform::render::native::ActiveGraphicsProfile(Device())!=GraphicsProfile::Xbox360)
        return true;
    output.active=true;
    output.shaderIndex=element->shaderIndex;
    if(!xbox360::GeometryShaderOverride(solidKey,elementIndex,
        element->shaderIndex,output.shaderIndex,output.hasGeometryOverride)) {
        profiles::FailGraphicsProfileRuntime(Device(),"Xbox geometry baseline mismatch");
        return false;
    }
    const unsigned diffuseSlot=element->textureSlots[0];
    const unsigned normalSlot=element->textureSlots[1];
    void* const textureTable=At<void*>(solid,0x2c);
    if(textureTable==nullptr) {
        profiles::FailGraphicsProfileRuntime(Device(),"Xbox geometry has no authored texture table");
        return false;
    }
    const unsigned diffuseTableKey=At<unsigned>(textureTable,diffuseSlot*8u);
    bool hasNameOverride=false;
    if(!xbox360::GeometryTextureKey(solidKey,diffuseSlot,diffuseTableKey,
                                    output.authoredKeys[0],hasNameOverride)) {
        profiles::FailGraphicsProfileRuntime(Device(),"Xbox diffuse name baseline mismatch");
        return false;
    }
    void* const diffuseRecord=At<void*>(textureTable,diffuseSlot*8u+4u);
    void* const defaultRecord=*::nfs::OpaqueAt<void*>(
        NFS_ADDR(::nfs::file::DefaultTextureEntrySlot()));
    if(!hasNameOverride && diffuseRecord!=nullptr && diffuseRecord!=defaultRecord)
        output.authoredKeys[0]=At<unsigned>(diffuseRecord,0x24u);
    for(unsigned slot=1;slot<5;++slot)
    {
        const unsigned slotIndex=element->textureSlots[slot];
        const unsigned tableKey=At<unsigned>(textureTable,slotIndex*8u);
        void* const record=At<void*>(textureTable,slotIndex*8u+4u);
        output.authoredKeys[slot]=record!=nullptr && record!=defaultRecord
            ? At<unsigned>(record,0x24u) : tableKey;
    }
    void* const normalRecord=At<void*>(textureTable,normalSlot*8u+4u);
    output.authoredEffectKey=diffuseRecord?At<unsigned>(diffuseRecord,0x28u):0u;
    const int* const viewModePointer=Global<const int*>(NFS_AT(bss_00982A20));
    xbox360::GeometryShaderInputs input{};
    input.profile=GraphicsProfile::Xbox360;
    input.baselineFormat=output.hasGeometryOverride?output.shaderIndex:
        At<unsigned>(originalShader,4u);
    input.diffuseRecord=diffuseRecord;
    input.normalRecord=normalRecord;
    input.defaultRecord=defaultRecord;
    input.grassComparisonRecord=At<void*>(textureTable,element->textureSlots[3]*8u+4u);
    input.solidKey=solidKey;
    input.meshShaderIndex=output.shaderIndex;
    input.diffuseSlot=static_cast<unsigned char>(diffuseSlot);
    input.normalSlot=static_cast<unsigned char>(normalSlot);
    input.diffuseKey=output.authoredKeys[0];
    input.diffuseEffectKey=output.authoredEffectKey;
    input.solidState=At<unsigned char>(solid,0x0du);
    input.viewMode=viewModePointer?*viewModePointer:0;
    input.grassEnabled=true;
    const auto outcome=xbox360::SelectXbox360GeometryShaderState(input);
    const unsigned selected=outcome.ownerFormat;
    output.shaderIndex=output.hasGeometryOverride?output.shaderIndex:element->shaderIndex;
    if(output.hasGeometryOverride || outcome.writesMaterial) {
        xbox360::GeometryShaderBinding binding{};
        if(selected>=24u && selected<=28u) {
            binding=xbox360::ResolveGeometryShader(Device(),
                {GraphicsProfile::Xbox360,xbox360::GeometryOverlayGeneration()},selected);
            if(!xbox360::IsGeometryShaderBindingCurrent(Device(),binding)) {
                profiles::FailGraphicsProfileRuntime(Device(),"Xbox geometry shader bank unavailable");
                return false;
            }
        } else if(selected<ShaderRegistry::SlotCount) {
            binding={ShaderRegistry::ReadVolatile(selected),
                     xbox360::GeometryOverlayGeneration(),0};
        }
        if(binding.shader==nullptr) {
            profiles::FailGraphicsProfileRuntime(Device(),"Xbox geometry shader selection invalid");
            return false;
        }
        output.sourceShader=binding.shader;
    } else {
        output.sourceShader=originalShader;
    }
    // Selector-specific pointer and serialized-index writes come from the
    // independently witnessed source outcomes.
    output.glassAssignment=outcome.glassAssignment;
    if(outcome.writesMeshShaderIndex) output.shaderIndex=outcome.meshShaderIndex;
    output.needsElementCopy=output.hasGeometryOverride || outcome.writesMeshShaderIndex ||
        outcome.writesMaterial || output.sourceShader!=originalShader;
    return true;
}

void PrepareElement(void* view, void* solid, RenderElement* element,
                    unsigned solidKey,unsigned elementIndex,
                    void*& transform, ModelRenderArguments& arguments,
                    unsigned skipCull, MaterialRuns& counts) {
    void* const initialMaterial = element->material;
    if (initialMaterial == nullptr ||
        !IsElementVisible(view, element, transform, skipCull)) return;
    ProfileGeometrySelection selection{};
    if(!SelectProfileGeometry(solid,solidKey,element,elementIndex,
                              initialMaterial,selection)) return;
    ElementResources resources;
    const auto result = ResolveElementResources(solid,solidKey,*element,
        selection.active?selection.sourceShader:initialMaterial,
        arguments.flags,resources,selection.authoredKeys);
    if (result == ElementResourceResult::ResetTransform) {
        transform = arguments.transform;
        return;
    }
    if (result == ElementResourceResult::Unavailable) return;
    RenderElement* drawElement=element;
    if(selection.active) {
        if(selection.needsElementCopy) {
            drawElement=static_cast<RenderElement*>(xbox360::RetainGeometryElementCopy(
                element,sizeof(RenderElement)));
            if(!drawElement) {
                profiles::FailGraphicsProfileRuntime(Device(),"Xbox geometry draw-copy allocation failed");
                return;
            }
            drawElement->shaderIndex=selection.shaderIndex;
            drawElement->material=selection.sourceShader;
        }
        for(unsigned slot=0;slot<5;++slot) {
            void* const source=resources.textures[slot];
            const bool diffuse=slot==0;
            const unsigned requestedKey=selection.authoredKeys[slot];
            const bool suppliedRecord=requestedKey==0x512aa2d8u ||
                requestedKey==0x8cf113a8u || requestedKey==0x8cf1a009u ||
                requestedKey==0x9051ebcdu || requestedKey==0xc3beec68u;
            const bool treeEffect=diffuse && (selection.authoredEffectKey==0xe128d5cfu ||
                selection.authoredEffectKey==0x91d0d1dcu ||
                selection.authoredEffectKey==0xee024fc6u);
            if(!suppliedRecord && !treeEffect && !selection.glassAssignment) continue;
            const void* const patched=xbox360::ResolveTextureMetadataCopy(
                requestedKey,selection.authoredEffectKey,source,diffuse,true,
                selection.glassAssignment);
            if(!patched) {
                profiles::FailGraphicsProfileRuntime(Device(),"Xbox texture metadata source unavailable");
                return;
            }
            resources.textures[slot]=const_cast<void*>(patched);
        }
    }
    counts.Count(resources.material);
    if (At<int>(resources.material, 4) == 4 && arguments.lightContext == nullptr)
        arguments.lightContext = At<void*>(view, 0x5c);
    void* const attachment = arguments.attachment;
    void* const lightContext = arguments.lightContext;
    transform = arguments.transform;
    const unsigned flags = arguments.flags;
    EffectDrawQueue::AppendIndexedFromTextures(drawElement, solid, flags,
        resources.material, resources.textures, transform, lightContext,
        resources.lightmap, attachment);
}

void ValidateReplacementCapacity(SceneModel* model) {
    if (model->replacements != nullptr &&
        model->replacementCount > kReplacementCapacity) __builtin_trap();
}
}  // namespace

void ModelRenderer::ResetMaterialHistograms() {
    volatile unsigned* const runs = MaterialRunHistogram();
    volatile unsigned* const elements = EmittedElementHistogram();
    for (unsigned index = 0; index <= kOverflowBucket; ++index) {
        runs[index] = 0u;
        elements[index] = 0u;
    }
}

void ModelRenderer::RunPreparedArguments(void* payload) {
    const auto& call=*static_cast<PreparedArgumentsCall*>(payload);
    PrepareArgumentsBody(call.view,*call.arguments);
}

void ModelRenderer::FinishPreparedArguments(void*) {
    xbox360::EndGeometryPreparation();
}

void ModelRenderer::PrepareArguments(void* view, ModelRenderArguments& arguments) {
    if(platform::render::native::ActiveGraphicsProfile(Device())!=GraphicsProfile::Xbox360) {
        PrepareArgumentsBody(view,arguments);
        return;
    }
    PreparedArgumentsCall call{view,&arguments};
    xbox360::BeginGeometryPreparation();
    platform::RunWithRuntimeCleanup(&RunPreparedArguments,&FinishPreparedArguments,&call);
}

void ModelRenderer::PrepareArgumentsBody(void* view, ModelRenderArguments& arguments) {
    preparation_timings::Scope timing(preparation_timings::Stage::Model);
        SceneModel* const initialModel = arguments.model;
    if (view == nullptr || initialModel == nullptr || !IsModelEnabled(initialModel->key))
        return;
    void* const solid = initialModel->solid;
    if (solid == nullptr) return;
    auto* const geometry = At<GeometryElements*>(solid, 0);
    if (geometry == nullptr || geometry->mesh == nullptr) return;
    void* transform = arguments.transform;
    world::Spin_73d3c0(initialModel, solid, transform);
    if (!IsSolidVisible(solid, transform)) return;
    void* savedSlots[kReplacementCapacity];
    static_assert(sizeof(savedSlots) == 0x200);
    SceneModel* restoreModel = arguments.model;
    if (restoreModel->replacements != nullptr) {
        ValidateReplacementCapacity(restoreModel);
        restoreModel->ApplyReplacementTextures(savedSlots);
    }
    MaterialRuns counts;
    int index = 0;
    if (geometry->count > 0) {
        const unsigned skipCull = arguments.flags & kSkipElementCull;
        unsigned offset = 0;
        for (;;) {
            auto* const elements = geometry->elements;
            const int count = geometry->count;
            const auto base = reinterpret_cast<std::uintptr_t>(elements);
            if (elements == nullptr || count <= index ||
                static_cast<unsigned>(count) > (kMaxAddress - base) / sizeof(RenderElement))
                break;
            auto* const element = reinterpret_cast<RenderElement*>(base + offset);
            PrepareElement(view,solid,element,At<unsigned>(solid,0x10u),
                           static_cast<unsigned>(index),transform,arguments,skipCull,counts);
            ++index;
            offset += sizeof(RenderElement);
            if (index >= geometry->count) break;
        }
        restoreModel = arguments.model;
    }
    timing.SetWork(static_cast<unsigned>(index), counts.emitted);
    counts.Publish();
    ValidateReplacementCapacity(restoreModel);
    restoreModel->RestoreReplacementTextures(savedSlots);
}

void ModelRenderer::PrepareVisibleElements(void* view, SceneModel* model,
                                           void* transform, void* lightContext,
                                           unsigned flags, void* attachment) {
    ModelRenderArguments arguments{model, transform, lightContext, flags, attachment};
    PrepareArguments(view, arguments);
}
}  // namespace nfs::render

// DEFAULTALPHA
NFS_BIND_CODE(0x00888dd0, nfs::render::InitializeDefaultAlphaTextureHash);
NFS_DIAGNOSTIC_CODE(0x00888dd0, nfs::render::InitializeDefaultAlphaTextureHash);
