#if defined(__i386__)
#include "game/render/lighting/scene_shader_publication.h"
#include "game/render/lighting/lighting_legacy_publication.h"
#include "platform/render/materials.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/runtime/flow/manager.h"
#include "game/render/textures/cube_map_targets.h"
#include "game/render/textures/frontend_textures.h"
#include "game/render/scene/scene_view.h"
#include "game/render/lighting/sky_lighting_state.h"
#include "game/render/lighting/xbox360_environment.h"
#include "game/render/shaders/xbox360_material_parameters.h"
#include "game/render/textures/road_reflection_targets.h"
#include "game/render/lighting/scene_light.h"
#include "game/render/lighting/shadow_targets.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/render.h"
#include "game/runtime/original_data/objects.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {

void Apply_6c6300(void* owner);
void* GetTextureInfo_503400(unsigned key, int warn, int unloaded);
void* NFS_STDCALL MatrixMultiply_7e7d5e(void* out, const void* first, const void* second);

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006D71F0, 521 bytes, thiscall, bare `ret`, no arguments.
//
// Slot 16 of vtable_008AF1F8. Four blocks of publishing to the material the
// object at +0x48 stands for, with the handles taken from the block at +0x44.
//
// Every one of those publishing calls is stdcall with the object as its first
// stack argument: the original writes `mov edx,[eax]` for the table and then
// `push edi; push ecx; push eax`, and no `add esp` follows. That is a COM
// interface, and the D3DX import two blocks down agrees.
//
// Block one blends a colour. The record the index at +0x04 of 0x00982A20
// selects may or may not carry a fade at +0x290; when it does not, the fade
// is zero, and the weight is one minus it. `fld st(0)` keeps that weight on
// the register stack at full width across all three multiplications while
// each product is rounded on its way into the frame, so the weight is a
// `long double` here. The fourth word of the block is a second reading from
// the same record, zero when the record is not there. The whole block is
// skipped when the handle at +0xC7C is zero.
//
// Block two publishes two more words and runs 0x006C6300 and 0x006C6450 --
// both cdecl, one argument, the caller cleaning up.
//
// Block three builds a matrix on the frame and multiplies the record's own
// matrix into it through D3DXMatrixMultiply (the thunk at 0x007E7D5E jumps
// through the import slot 0x008904B0). The destination and the second source
// are the same sixteen floats deliberately -- the original passes the one
// address twice -- and the import buffers, which is what makes that legal.
// The frame is aligned to sixteen for the same reason the original aligns it.
// The result is never read afterwards; the original discards this product.
//
// The `je` before the call comes from `add eax,0x9195E0` setting the flags,
// so the test is on the sum, not on the index -- the address, not the record.
//
// Block four publishes a word chosen by a flag and the reciprocal of the
// active shadow width. `fild` then `fdivr` is one over the width; `fstp` rounds
// it, and the word that goes out is the rounded bits.
namespace {
SceneShaderEnvironment LegacySceneEnvironment() {
    auto lighting=lighting_legacy::Services();
    SceneShaderEnvironment environment{
        nullptr,lighting,
        Global<float>(NFS_AT(data_009018C4)),Global<unsigned>(NFS_AT(data_008FADC0)),
        Global<int>(NFS_AT(data_00901830)),Global<unsigned>(NFS_AT(bss_00982C08)),
        [](void*) {return reinterpret_cast<SceneShaderFrame*>(NFS_OBJ(bss_00982A20));},
        [](void*,unsigned index) {
            void* const record=SceneViewRegistry::Get(index)->unknown68;
            return SceneShaderEnvironmentRecord{record?&At<float>(record,0x290):nullptr,record?&At<float>(record,0x36a0):nullptr};
        },
        [](void*,unsigned index)->const float* {
            SceneView* const view=SceneViewRegistry::Get(index);
            return view?reinterpret_cast<const float*>(static_cast<const unsigned char*>(view->platform)+0x40):nullptr;
        },
        [](void*) {return xbox360_environment::ActiveGraphicsProfile()==GraphicsProfile::Xbox360;},
        [](void*)->LightShaderState& {return *static_cast<LightShaderState*>(NFS_OBJ(bss_00982C80));},
        [](void*) {return RoadReflectionTargets::Slots().primaryTexture;},
        [](void*) {return ShadowTargets::LiveSlots().depthTexture;},
        [](void*) {return ShadowTargets::LiveSlots().colourTexture;},
        [](void*) {return ShadowTargets::Width();},
        [](void*,platform::render::Material* material,void* handle,void* texture) {
            platform::render::MaterialSetTexture(material,static_cast<platform::render::MaterialParameter*>(handle),texture);
        },
        [](void*,platform::render::Material* material,void* handle,unsigned value) {
            platform::render::MaterialSetFloatWords(material,static_cast<platform::render::MaterialParameter*>(handle),value);
        },
        [](void*,float* out,const float* first,const float* second) {MatrixMultiply_7e7d5e(out,first,second);}
    };
    return environment;
}

SceneShaderTextureEnvironment LegacyTextureEnvironment(SceneShaderEnvironment& environment) {
    return {environment,
        Global<unsigned char>(NFS_AT(data_008F945B)),Global<unsigned>(NFS_AT(bss_00982C88)),
        Global<SceneShaderTexture*>(NFS_AT(bss_00988568)),
        [](void*) {return Global<int>(NFS_AT(publishedGameFlow,__builtin_offsetof(game::GameFlowManager,state)))==6;},
        [](void*,bool inGame)->void* {
            const auto& slots=CubeMapTargets::Slots();
            return inGame?(Xbox360DynamicEnvironmentActive()?CubeMapTargets::SamplingSnapshot():slots.renderTexture):FrontendTextures::EnvironmentCube(slots.managedTexture);
        },
        [](void*,unsigned key) {
            void* const info=GetTextureInfo_503400(key,1,0);
            return SceneShaderTextureLookup{info!=nullptr,info?*static_cast<SceneShaderTexture**>(info):nullptr};
        },
        [](void*) {return ShadowTargets::Height();},
        [](void*) {return reinterpret_cast<const float*>(reinterpret_cast<const unsigned char*>(NFS_OBJ(bss_00919C70,.field_00))+0x40);},
        [](void*,platform::render::Material* material,void* handle,const float* value) {
            platform::render::MaterialSetMatrix(material,static_cast<platform::render::MaterialParameter*>(handle),value);
        }};
}
} // namespace
void NFS_THISCALL PublishEnvironmentAndShadow(LightShaderState* obj) {
    auto environment=LegacySceneEnvironment();
    PublishSceneEnvironmentAndShadow(*obj,environment);
}

// 0x006D6AA0, 564 bytes, thiscall, bare `ret`. Slot 4 of vtable_008AF1F8.
//
// The same subsystem as PublishEnvironmentAndShadow above, the same four
// interfaces and the same two helpers around them, but a different order and
// a different last block: where that body multiplies a fixed half-scale
// matrix into the view and drops the answer, this one offsets the matrix by
// half a texel of the shadow map and hands the product to slot 0x98 of
// another object's material.
//
// Four things had to come out of the disassembly rather than out of the
// neighbour.
//
// The record the tint block ends on is reached as `imul eax,eax,0x70` and
// then `mov edx,[eax+0x919648]`, so 0x00919648 is the base the original
// names -- not 0x009195E0 plus 0x68, which is how the neighbouring body
// writes the same place. OpaqueAt holds that base in a register, because a
// base plus a scaled index is one of the forms GCC folds into a literal the
// original never mentions. Nothing on this path is guarded: neither the
// object at 0x009B392C, nor the one at 0x00982A20, nor the record itself is
// tested before it is read, and the original tests none of them either.
//
// The dispatch on +0x4 is a jump table over 0..0x12 whose byte index has two
// targets, so the block runs for 0, 1, 3, 4, 5 and 18 and for nothing else.
// The tail after the shared part belongs to 18 alone (`cmp [esi+0x4],0x12;
// jne`) and to a positive count at +0x38.
//
// Both halves of the half-texel offset go through `fstp`, so both are
// rounded to float before they land in the matrix. The constant 0x008933D4 is read at each of the
// four places the original reads it rather than once into a name.
//
// The destination of the import at 0x007E7D5E is a sixteen-float buffer of
// its own -- the original gives it 0x60..0x9F of a frame sized 0xA0 -- and
// not the source, which is how the neighbouring body calls the same import.
void NFS_THISCALL PublishShadowProjection(LightShaderState* obj) {
    auto environment=LegacySceneEnvironment();
    auto textures=LegacyTextureEnvironment(environment);
    PublishSceneShadowProjection(*obj,textures);
}

// 0x006C5B80, 230 bytes, thiscall, bare `ret`. Slot 22 of vtable_008AF1F8.
//
// With the byte at 0x008F945B set, the current shader (0x00982C80) first
// takes a texture under +0x3E4 of its handles: 0x00982A30 when the word at
// 0x00925E90 is 6, 0x00982A64 otherwise. Then the shadow tail; with the word
// at 0x00982C08 set it publishes 0x00982CF8 under +0xC04 and 0x00982CF0
// under +0xB8C, and without it only 0x00982CF0 under +0xC04.
void NFS_THISCALL PublishShadowTextures(LightShaderState* obj) {
    auto environment=LegacySceneEnvironment();
    auto textures=LegacyTextureEnvironment(environment);
    PublishSceneShadowTextures(*obj,textures);
}

// 0x006D7400, 228 bytes, thiscall, bare `ret`. Slot 13 of vtable_008AF1F8.
//
// The texture record named by the hash at 0x00982C88 is looked up; when
// there is one, its first word replaces the one kept at 0x00988568, and
// +0x18 of what that word points at goes to the current shader under +0xF74
// of its handles -- the old word when the lookup found nothing. 0x006C6300
// and 0x006C6450 run on this shader, and the shadow tail follows for the
// kinds at +0x04 the byte table at 0x006D74EC sends on: 0, 1, 3, 4, 5 and
// 18, the same six 0x006C5E20 answers for.
void NFS_THISCALL PublishSharedTexturesAndLighting(LightShaderState* obj) {
    auto environment=LegacySceneEnvironment();
    auto textures=LegacyTextureEnvironment(environment);
    PublishSceneSharedTexturesAndLighting(*obj,textures);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006d71f0, nfs::render::PublishEnvironmentAndShadow);
NFS_DIAGNOSTIC_CODE(0x006d71f0, nfs::render::PublishEnvironmentAndShadow);
NFS_BIND_CODE(0x006d6aa0, nfs::render::PublishShadowProjection);
NFS_DIAGNOSTIC_CODE(0x006d6aa0, nfs::render::PublishShadowProjection);
NFS_BIND_CODE(0x006c5b80, nfs::render::PublishShadowTextures);
NFS_DIAGNOSTIC_CODE(0x006c5b80, nfs::render::PublishShadowTextures);
NFS_BIND_CODE(0x006d7400, nfs::render::PublishSharedTexturesAndLighting);
NFS_DIAGNOSTIC_CODE(0x006d7400, nfs::render::PublishSharedTexturesAndLighting);

#endif
