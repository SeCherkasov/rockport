#include "game/render/lighting/xbox360_shadow.h"
#include "platform/render/materials.h"
#include "game/render/shaders/shader_execution.h"
#include "game/render/shaders/shader_types.h"
#include "game/render/shaders/xbox360_parameters.h"
#include "game/render/profiles/graphics_profile_runtime.h"
#include "platform/render/native.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::render {
namespace {
template<class T> volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}

template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

using ShaderHook = void NFS_THISCALL(void* shader);

void InvokeHook(ShaderBase& shader, unsigned slot) {
    void* const table = At<void*>(&shader, offsetof(ShaderBase, vptr));
    At<ShaderHook*>(table, slot)(&shader);
}

void* ShaderEffect(ShaderBase& shader) {
    return At<void*>(&shader, offsetof(ShaderBase, material));
}
}

long ShaderExecution::Begin(ShaderBase& shader) {
    Global<void*>(NFS_AT(bss_00982C80)) = &shader;
    InvokeHook(shader, 0x4);
    void* const declaration = At<void*>(&shader, offsetof(ShaderBase, vertexDeclaration));
    void* const device = Global<void*>(NFS_AT(bss_00982BDC));
    platform::render::SetVertexDeclaration(device, declaration);
    // The device callback can replace the effect. Read it after that call.
    void* const effect = ShaderEffect(shader);
    if (platform::render::native::ActiveGraphicsProfile(device) == GraphicsProfile::Xbox360 &&
        PublishXbox360Parameters(shader, device) != 0)
        profiles::FailGraphicsProfileRuntime(device,"global material parameter producer failed");
    const long phase = platform::render::SelectPreparedProfileDepthTechnique(
        static_cast<platform::render::Material*>(effect), xbox360_shadow::DepthPassActive());
    if (phase < 0) return phase;
    unsigned passes;
    const long result = platform::render::BeginMaterial(
        static_cast<::nfs::platform::render::Material*>(effect), &passes, 0);
    if (result >= 0) At<unsigned>(&shader, offsetof(ShaderBase, passCount)) = passes;
    return result;
}

long ShaderExecution::End(ShaderBase& shader) {
    InvokeHook(shader, 0x8);
    const long result = platform::render::EndMaterial(static_cast<::nfs::platform::render::Material*>(ShaderEffect(shader)));
    Global<void*>(NFS_AT(bss_00982C80)) = nullptr;
    return result;
}

long ShaderExecution::BeginPass(ShaderBase& shader, unsigned pass) {
    return platform::render::BeginMaterialPass(static_cast<::nfs::platform::render::Material*>(ShaderEffect(shader)), pass);
}

long ShaderExecution::Commit(ShaderBase& shader) {
    return platform::render::CommitMaterial(static_cast<::nfs::platform::render::Material*>(ShaderEffect(shader)));
}

long ShaderExecution::EndPass(ShaderBase& shader) {
    return platform::render::EndMaterialPass(static_cast<::nfs::platform::render::Material*>(ShaderEffect(shader)));
}

long ShaderExecution::DisableTextureTransforms() {
    long result = 0;
    for (unsigned stage = 0; stage < 4; ++stage) {
        void* const device = Global<void*>(NFS_AT(bss_00982BDC));
        result = platform::render::ClearTextureProjection(device, stage);
    }
    return result;
}

// These six entries retain the original vtable and registration contracts.
long NFS_THISCALL BeginShader_6c5450(void* self, [[maybe_unused]] unsigned unused) {
    return ShaderExecution::Begin(*static_cast<ShaderBase*>(self));
}
long NFS_THISCALL EndShader_6c5490(void* self) {
    return ShaderExecution::End(*static_cast<ShaderBase*>(self));
}
long NFS_THISCALL BeginShaderPass_6c54b0(void* self, unsigned pass) {
    return ShaderExecution::BeginPass(*static_cast<ShaderBase*>(self), pass);
}
long NFS_THISCALL CommitShader_6c54d0(void* self) {
    return ShaderExecution::Commit(*static_cast<ShaderBase*>(self));
}
long NFS_THISCALL EndShaderPass_6c54e0(void* self) {
    return ShaderExecution::EndPass(*static_cast<ShaderBase*>(self));
}
long DisableTextureTransforms_6c5c90() {
    return ShaderExecution::DisableTextureTransforms();
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006c5450, nfs::render::BeginShader_6c5450);
NFS_DIAGNOSTIC_CODE(0x006c5450, nfs::render::BeginShader_6c5450);
NFS_BIND_CODE(0x006c5490, nfs::render::EndShader_6c5490);
NFS_DIAGNOSTIC_CODE(0x006c5490, nfs::render::EndShader_6c5490);
NFS_BIND_CODE(0x006c54b0, nfs::render::BeginShaderPass_6c54b0);
NFS_DIAGNOSTIC_CODE(0x006c54b0, nfs::render::BeginShaderPass_6c54b0);
NFS_BIND_CODE(0x006c54d0, nfs::render::CommitShader_6c54d0);
NFS_DIAGNOSTIC_CODE(0x006c54d0, nfs::render::CommitShader_6c54d0);
NFS_BIND_CODE(0x006c54e0, nfs::render::EndShaderPass_6c54e0);
NFS_DIAGNOSTIC_CODE(0x006c54e0, nfs::render::EndShaderPass_6c54e0);
NFS_BIND_CODE(0x006c5c90, nfs::render::DisableTextureTransforms_6c5c90);
NFS_DIAGNOSTIC_CODE(0x006c5c90, nfs::render::DisableTextureTransforms_6c5c90);
