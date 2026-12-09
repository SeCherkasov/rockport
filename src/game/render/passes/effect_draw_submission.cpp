#include "game/render/passes/effect_draw_numeric.h"
#include "platform/render/materials.h"
#include "game/render/scene/frame_counters.h"
#include "game/render/device/render_pass_publication.h"
#include "game/render/scene/frame_render_flags.h"
#include "game/render/device/render_state.h"
#include "game/render/lighting/material_constants.h"
#include "game/render/shaders/xbox360_material_parameters.h"
#include "game/render/profiles/graphics_profile_runtime.h"
#include "game/render/lighting/directional_lights.h"
#include "game/render/scene/frame_matrices.h"
#include "game/render/passes/effect_draw_queue.h"
#include "game/render/scene/xbox360_geometry_overlay.h"
#include "game/render/passes/effect_draw_record.h"
#include "game/render/scene/preparation_timings.h"
#include "platform/render.h"
#include "game/render/geometry/upload_budget.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/shaders/shader_types.h"
#include "game/render/shaders/xbox360_parameters.h"
#include "game/render/shaders/xbox360_grass_textures.h"
#include "platform/render/native.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
int NFS_THISCALL Upload_6be590(void* self);
}  // namespace nfs::car

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
void NFS_THISCALL Release_45f2e0(void* self, void* block);
}  // namespace nfs::memory

namespace nfs::render {
namespace {

template <class T>
volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

template <class T>
volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using This6e0200Fn = int NFS_THISCALL (void* self);
using Pair6e0200Fn = void(void* first, unsigned second);
using Word6e0200Fn = void(unsigned first, unsigned second);

// The three jump tables at 0x006E0710, 0x006E072C and 0x006E0748 share one
// index table: effect kinds 0, 1, 3, 4, 5 and 0x12 take the first target,
// every other kind up to 0x12 and anything above take the second.
bool UsesTechnique(unsigned kind) {
    switch (kind) {
    case 0x00:
    case 0x01:
    case 0x03:
    case 0x04:
    case 0x05:
    case 0x12:
        return true;
    default:
        return false;
    }
}

// EndPass, the wrapper's slot 8, End, and the current effect forgotten.
void UnbindShader(unsigned char* effect) {
    void* fx = At<void*>(effect, __builtin_offsetof(ShaderBase, material));
    ::nfs::platform::render::EndMaterialPass(static_cast<::nfs::platform::render::Material*>(fx));
    Slot<This6e0200Fn>(effect, 0x8)(effect);
    fx = At<void*>(effect, __builtin_offsetof(ShaderBase, material));
    ::nfs::platform::render::EndMaterial(static_cast<::nfs::platform::render::Material*>(fx));
    Global<unsigned>(NFS_AT(bss_00982C80)) = 0;
}

// Slot 0x30 turns the handle word into a technique, slot 0xE8 selects it.
void SelectTechnique(EffectDrawRecord* record, unsigned handle) {
    void* fx = At<void*>(static_cast<unsigned char*>(record->shader), __builtin_offsetof(ShaderBase, material));
    const unsigned technique = reinterpret_cast<unsigned>(::nfs::platform::render::TechniqueAt(static_cast<::nfs::platform::render::Material*>(fx), handle));
    fx = At<void*>(static_cast<unsigned char*>(record->shader), __builtin_offsetof(ShaderBase, material));
    ::nfs::platform::render::SelectTechnique(static_cast<::nfs::platform::render::Material*>(fx),static_cast<::nfs::platform::render::MaterialTechnique*>(reinterpret_cast<void*>(technique)));
}

// The record's effect becomes current: its slot 4, then the device's slot
// 0x15C with the word at +0x4C.
unsigned char* BindShader(EffectDrawRecord* record) {
    unsigned char* const effect = static_cast<unsigned char*>(record->shader);
    Global<unsigned char*>(NFS_AT(bss_00982C80)) = effect;
    Slot<This6e0200Fn>(effect, 0x4)(effect);
    void* const device = NFS_OBJ(bss_00982BDC, .field_00);
    ::nfs::platform::render::SetVertexDeclaration(device, reinterpret_cast<void*>(At<unsigned>(effect, __builtin_offsetof(ShaderBase, vertexDeclaration))));
    return effect;
}

unsigned TechniqueHandle(EffectDrawRecord* record) {
    unsigned char* const effect = static_cast<unsigned char*>(record->shader);
    return At<unsigned>(effect, 0x18 + record->techniqueIndex * 4);
}

unsigned char* ApplyRecordBindings(EffectDrawRecord* record) {
    ::nfs::CodeAt<Pair6e0200Fn>(0x006c6d10u)(
        record->parameters, record->flags);
    FrameMatrices::Publish(
        reinterpret_cast<const void*>(record->renderFlags),
        At<unsigned>(NFS_OBJ(bss_00982A20), 0x4));
    unsigned char* material = nullptr;
    if (record->kind == 0) {
        material = *static_cast<unsigned char**>(record->material);
        unsigned char* const current =
            Global<unsigned char*>(NFS_AT(bss_00982C80));
        if (UsesTechnique(At<unsigned>(current, __builtin_offsetof(ShaderBase, formatIndex))) &&
            Global<int>(NFS_AT(data_00901830)) > 0) {
            void* const fx = At<void*>(current, __builtin_offsetof(ShaderBase, material));
            const float value = static_cast<float>(
                NFS_OBJ(bss_00982BA8) +
                (NFS_OBJ(sharedUnitAndBaseInterface, .unity) -
                 LiveRenderPass().effectLevel));
            ::nfs::platform::render::MaterialSetFloat(static_cast<::nfs::platform::render::Material*>(fx),static_cast<::nfs::platform::render::MaterialParameter*>(reinterpret_cast<void*>(At<unsigned>(At<unsigned char*>(current, 0x44),
                             0x86c))), value);
        }
    }
    if (record->binding14 != 0) {
        DirectionalLights::Apply(reinterpret_cast<LightContext*>(record->binding14),
                                 reinterpret_cast<const void*>(record->renderFlags));
    }
    if (record->binding18 != 0) {
        MaterialConstants::Apply(
            *reinterpret_cast<MaterialLightingParameters*>(record->binding18), record->flags);
    }

    void* const device = NFS_OBJ(bss_00982BDC, .field_00);
    if (record->kind == 0 &&
        platform::render::native::ActiveGraphicsProfile(device) == GraphicsProfile::Xbox360) {
        auto* const shader = static_cast<ShaderBase*>(record->shader);
        if (PublishXbox360DrawAmbientParameters(*shader, record->material,
                reinterpret_cast<const void*>(record->parameters[0])) != 0)
            profiles::FailGraphicsProfileRuntime(device, "draw ambient parameter producer missing");
    }
    return material;
}

void DrawIndexedRecord(EffectDrawRecord* record, unsigned char* material) {
    unsigned char* const mesh = At<unsigned char*>(record, 0);
    if (record->meshBinding != 0) {
        ShaderBase::PublishMatrixPalette(record->meshBinding, mesh);
    }
    bool draw = true;
    if (At<unsigned>(mesh, 0x54) == 0 &&
        At<unsigned>(mesh, 0x3c) != 0) {
        if (!HasMeshUploadBudget() ||
            At<unsigned>(material, 0x28) == 0) {
            draw = false;
        } else {
            ::nfs::car::Upload_6be590(material);
            RecordMeshUpload();
        }
    }
    if (draw) {
        void* const buffer = At<void*>(mesh, 0x54);
        if (buffer != ::nfs::render::RenderState::CachedVertexBuffer()) {
            const unsigned stride = At<unsigned>(
                Global<unsigned char*>(NFS_AT(bss_00982C80)), 0x8);
            void* const device = NFS_OBJ(bss_00982BDC, .field_00);
            ::nfs::platform::render::SetStreamSource(device, 0, buffer, 0, stride);
            ::nfs::render::RenderState::RememberVertexBuffer(At<void*>(mesh, 0x54));
            ++FrameCounters::Current().vertexBufferChanges;
        }
        const unsigned indices = At<unsigned>(material, 0x28);
        if (indices != ::nfs::render::RenderState::CachedIndexBuffer()) {
            void* const device = NFS_OBJ(bss_00982BDC, .field_00);
            ::nfs::platform::render::SetIndices(device, reinterpret_cast<void*>(indices));
            ::nfs::render::RenderState::RememberIndexBuffer(At<unsigned>(material, 0x28));
            ++FrameCounters::Current().indexBufferChanges;
        }
        if (At<unsigned>(material, 0x2c) != 0 &&
            At<unsigned>(mesh, 0x3c) < 0xffff) {
            int count = At<int>(
                static_cast<unsigned char*>(record->shader), 0x14);
            unsigned char* const current =
                Global<unsigned char*>(NFS_AT(bss_00982C80));
            const unsigned kind = At<unsigned>(current, __builtin_offsetof(ShaderBase, formatIndex));
            bool single = false;
            if (kind == 0x13 &&
                ::nfs::render::frame_render_flags::SkyLayerUsesSinglePass() != 0) {
                single = true;
            } else if ((NFS_OBJ(bss_00982B25) == 0 ||
                        *Global<int*>(NFS_AT(bss_00982A20)) != 0) &&
                       At<unsigned char>(current, 0x40) != 0 &&
                       (kind == 0 || kind == 4 || kind == 2)) {
                single = true;
            }
            if (single) {
                count = 1;
            }
            for (int pass = 0; pass < count; ++pass) {
                bool appliedByBegin = false;
                if (pass > 0) {
                    void* fx = At<void*>(
                        static_cast<unsigned char*>(record->shader), 0x48);
                    ::nfs::platform::render::EndMaterialPass(static_cast<::nfs::platform::render::Material*>(fx));
                    fx = At<void*>(
                        static_cast<unsigned char*>(record->shader), 0x48);
                    appliedByBegin = ::nfs::platform::render::BeginMaterialPass(static_cast<::nfs::platform::render::Material*>(fx), static_cast<unsigned>(pass)) == 0;
                }
                void* const fx = At<void*>(
                    static_cast<unsigned char*>(record->shader), 0x48);
                // A successful Begin already applied this pass; no bindings
                // change before the draw. Pass zero and failed Begin still commit.
                if (!appliedByBegin) ::nfs::platform::render::CommitMaterial(static_cast<::nfs::platform::render::Material*>(fx));
                void* const device = NFS_OBJ(bss_00982BDC, .field_00);
                ::nfs::platform::render::SubmitIndexed(device, ::nfs::platform::render::gpu::Primitive::Triangles, 0, At<unsigned>(mesh, 0x44), (At<unsigned>(mesh, 0x40)) * 3u);
                ++FrameCounters::Current().indexedBatches;
            }
            if (count > 1) {
                // The next queued mesh can reuse this owner without Begin.
                // It must start at pass zero, rather than inheriting the last
                // mesh's blended/depth-only tail pass.
                auto* const fx = static_cast<platform::render::Material*>(
                    At<void*>(record->shader, offsetof(ShaderBase, material)));
                platform::render::EndMaterialPass(fx);
                platform::render::BeginMaterialPass(fx,0);
            }
            FrameCounters::Current().indexedTriangles +=
                At<unsigned>(mesh, 0x3c) / 3;
        }
    }
}

void DrawImmediateRecord(EffectDrawRecord* record) {
    void* device = NFS_OBJ(bss_00982BDC, .field_00);
    unsigned char* const list = At<unsigned char*>(record, 0);
    ::nfs::platform::render::SetPipelineProperty(device, ::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 0);
    unsigned char* const current =
        static_cast<unsigned char*>(record->shader);
    ::nfs::render::RenderState::ForgetVertexBuffer();
    int count = At<int>(current, 0x14);
    void* const fx = At<void*>(current, __builtin_offsetof(ShaderBase, material));
    ::nfs::platform::render::CommitMaterial(static_cast<::nfs::platform::render::Material*>(fx));
    if (count > 0) {
        do {
            device = NFS_OBJ(bss_00982BDC, .field_00);
            ::nfs::platform::render::SubmitVertices(device, ::nfs::platform::render::gpu::Primitive::TriangleStrip, (At<unsigned>(list, 0) - 2) + 2u, list + 4, 0x18);
        } while (--count != 0);
    }
    device = NFS_OBJ(bss_00982BDC, .field_00);
    ::nfs::platform::render::SetPipelineProperty(device, ::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 1);
    ++FrameCounters::Current().immediateBatches;
    ::nfs::memory::Release_45f2e0(
        NFS_OBJ(bss_00982AC0), list);
}

}  // namespace

void EffectDrawQueue::DrawPending() {
    Counts& counts = PendingCounts();
    volatile int& count = counts.records;
    const int total = count;
    preparation_timings::Scope timing(preparation_timings::Stage::Draw);
    timing.SetWork(total > 0 ? static_cast<unsigned>(total) : 0u);
    if (total == 0) {
        return;
    }
    unsigned char* last = nullptr;
    volatile unsigned* entry = reinterpret_cast<unsigned*>(
        static_cast<volatile SortKeyStorage&>(SortKeys()).begin);
    if (total > 0) {
        EffectDrawRecord* const records = Records();
        unsigned previous = 0;
        int index = 0;
        do {
            EffectDrawRecord* const record = ::nfs::Opaque(&records[entry[0]]);
            unsigned passes=0;
            unsigned repasses=0;
            unsigned* counter = nullptr;
            unsigned char* bound = nullptr;
            unsigned char* const effect = static_cast<unsigned char*>(record->shader);
            auto* const shader=static_cast<ShaderBase*>(record->shader);
            void* const device=NFS_OBJ(bss_00982BDC, .field_00);
            const bool xbox=platform::render::native::ActiveGraphicsProfile(device)==GraphicsProfile::Xbox360;
            auto* const grassTechnique=xbox ? xbox360::GrassDrawTechnique(*shader,
                reinterpret_cast<const void*>(record->parameters[0])) : nullptr;
            if(grassTechnique && shader->technique!=grassTechnique) {
                // Material selection must precede BeginMaterial. A same-owner
                // missing/present/missing sequence still ends the active pass.
                if(last==effect) { UnbindShader(last); last=nullptr; }
                platform::render::SelectTechnique(shader->material,grassTechnique);
                shader->technique=grassTechnique;
            }
            if (last != effect) {
                if (last != nullptr) {
                    UnbindShader(last);
                }
                unsigned char* const next = static_cast<unsigned char*>(record->shader);
                if (At<int>(NFS_OBJ(bss_00982A20), 0x4) == 1) {
                    if (UsesTechnique(At<unsigned>(next, __builtin_offsetof(ShaderBase, formatIndex)))) {
                        SelectTechnique(record,
                                               TechniqueHandle(record));
                    }
                } else if (At<unsigned>(next, __builtin_offsetof(ShaderBase, formatIndex)) == 4) {
                    SelectTechnique(
                        record,
                        At<unsigned>(static_cast<unsigned char*>(record->shader), 0x18));
                }
                bound = BindShader(record);
                counter = &passes;
            } else if (UsesTechnique(At<unsigned>(effect, __builtin_offsetof(ShaderBase, formatIndex))) &&
                       record->techniqueIndex != previous) {
                if (last != nullptr) {
                    UnbindShader(last);
                }
                SelectTechnique(record, TechniqueHandle(record));
                bound = BindShader(record);
                counter = &repasses;
            }
            if (bound != nullptr) {
                void* fx = At<void*>(bound, __builtin_offsetof(ShaderBase, material));
                ::nfs::render::BeginMaterialWithXbox360Parameters(static_cast<::nfs::platform::render::Material*>(fx),static_cast<unsigned*>(counter), 0);
                // Prepared Xbox techniques can have a different pass count from
                // their PC owner (trees add an alpha-blended fringe pass).
                // DrawIndexedRecord must consume the count returned by Begin.
                shader->passCount=grassTechnique ?
                    xbox360::GrassDrawPassCount(*shader,*counter) : *counter;
                fx = At<void*>(static_cast<unsigned char*>(record->shader), __builtin_offsetof(ShaderBase, material));
                ::nfs::platform::render::BeginMaterialPass(static_cast<::nfs::platform::render::Material*>(fx), 0);
                ++FrameCounters::Current().effectPassStarts;
                last = static_cast<unsigned char*>(record->shader);
            }

            previous = record->techniqueIndex;
            unsigned char* const material = ApplyRecordBindings(record);
            if (record->kind == 0) DrawIndexedRecord(record, material);
            else DrawImmediateRecord(record);
            entry += 2;
            ++index;
        } while (index < count);
        if (last != nullptr) {
            UnbindShader(last);
        }
    }
    ::nfs::render::RenderState::ForgetIndexBuffer();
    counts.weight = 0;
    count = 0;
    xbox360::ReleaseQueuedGeometryCopies();
}

void EffectDrawRecord::Submit() {
    ::nfs::CodeAt<Pair6e0200Fn>(0x006c6d10u)(parameters, flags);
    FrameMatrices::Publish(reinterpret_cast<const void*>(renderFlags),
        At<unsigned>(NFS_OBJ(bss_00982A20), 4));
    unsigned char* indices = nullptr;
    if (kind == 0) {
        // This entry captures the current shader before the material, unlike
        // the queued path. Keep its fog expression extended until the sink.
        auto* const effect = Global<unsigned char*>(NFS_AT(bss_00982C80));
        const unsigned shaderKind = At<unsigned>(effect, 4);
        indices = At<unsigned char*>(material, 0);
        if (UsesTechnique(shaderKind) && Global<int>(NFS_AT(data_00901830)) > 0) {
            const float value = EffectFogLevel(NFS_OBJ(bss_00982BA8), LiveRenderPass().effectLevel);
            void* const fx = At<void*>(effect, 0x48);
            platform::render::MaterialSetFloat(static_cast<::nfs::platform::render::Material*>(fx),static_cast<::nfs::platform::render::MaterialParameter*>(reinterpret_cast<void*>(At<unsigned>(At<void*>(effect, 0x44), 0x86c))),
                value);
        }
    }
    if (binding14 != 0)
        DirectionalLights::Apply(reinterpret_cast<LightContext*>(binding14),
                                 reinterpret_cast<const void*>(renderFlags));
    if (binding18 != 0)
        MaterialConstants::Apply(*reinterpret_cast<MaterialLightingParameters*>(binding18), flags);

    if (kind != 0) DrawImmediateRecord(this);
    else DrawIndexedRecord(this, indices);
}

void NFS_THISCALL SubmitBatch_6d7660(void* self) {
    static_cast<EffectDrawRecord*>(self)->Submit();
}

void DrawEffectQueue_6e0200() { EffectDrawQueue::DrawPending(); }

}  // namespace nfs::render

NFS_BIND_CODE(0x006e0200, nfs::render::DrawEffectQueue_6e0200);
NFS_DIAGNOSTIC_CODE(0x006e0200, nfs::render::DrawEffectQueue_6e0200);

NFS_BIND_CODE(0x006d7660, nfs::render::SubmitBatch_6d7660);
NFS_DIAGNOSTIC_CODE(0x006d7660, nfs::render::SubmitBatch_6d7660);
