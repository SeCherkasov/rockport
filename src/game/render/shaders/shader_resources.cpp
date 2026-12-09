#include "platform/render/materials.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/render/shaders/alpha_state.h"
#include "game/render/shaders/shader_resources.h"
#include "game/render/device/resources.h"
#include "game/render/shaders/shader_types.h"
#include "game/string/string.h"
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

void* ShaderEffect(ShaderBase& shader) {
    return At<void*>(&shader, offsetof(ShaderBase, material));
}

template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

enum class DefaultParameter : unsigned {
    BlendState = 3,
    MagnificationFilter = 4,
    MinificationFilter = 5,
    MipFilter = 6,
    Anisotropy = 7,
    ColourWriteMode = 9,
    CullMode = 11,
    FrontendColourWrite = 28,
    FogEnabled = 38,
};

void* ParameterHandle(ShaderBase& shader, DefaultParameter parameter) {
    void* const table = At<void*>(&shader, offsetof(ShaderBase, params));
    const unsigned offset = static_cast<unsigned>(parameter) * sizeof(ShaderParam);
    return At<void*>(table, offset + offsetof(ShaderParam, handle));
}

unsigned SupportedFilter(bool supported) {
    const unsigned level = Global<unsigned>(NFS_AT(data_00901818));
    if (static_cast<int>(level) <= 1 || level != 2u) {
        return static_cast<unsigned>(platform::render::gpu::Filter::Linear);
    }
    if (!supported) {
        return static_cast<unsigned>(platform::render::gpu::Filter::Linear);
    }
    const unsigned vendor = DeviceResources::VolatileAdapterIdentity().vendorId;
    return static_cast<unsigned>(vendor != 0x102bu
        ? platform::render::gpu::Filter::Anisotropic : platform::render::gpu::Filter::Linear);
}

void FreeStorage(void* block) {
    // Retain the existing heap/EH boundary until its runtime owner is migrated.
    ::nfs::memory::runtime::Release(block);
}
}

void ShaderResources::BindParameters(ShaderBase& shader) {
    auto* const material = static_cast<platform::render::Material*>(ShaderEffect(shader));
    const unsigned count = platform::render::ParameterCount(material);
    for (unsigned index = 0; index < count; ++index) {
        auto* const parameter = platform::render::ParameterAt(material, index);
        const char* const semantic = platform::render::ParameterSemantic(parameter);
        if (semantic == nullptr || *semantic == '\0') continue;
        const unsigned hash = str::Hash(semantic);
        void* const table = At<void*>(&shader, offsetof(ShaderBase, params));
        for (unsigned entry = 0; entry < kShaderParamCount; ++entry) {
            const unsigned offset = entry * sizeof(ShaderParam);
            if (At<unsigned>(table, offset + offsetof(ShaderParam, hash)) == hash) {
                At<platform::render::MaterialParameter*>(table,
                    offset + offsetof(ShaderParam, handle)) = parameter;
                break;
            }
        }
    }
}

void ShaderResources::ApplyDefaults(ShaderBase& shader) {
    if (void* const handle = ParameterHandle(shader, DefaultParameter::CullMode)) {
        platform::render::MaterialSetInt(static_cast<::nfs::platform::render::Material*>(ShaderEffect(shader)),static_cast<::nfs::platform::render::MaterialParameter*>(handle),
            static_cast<unsigned>(platform::render::gpu::CullMode::None));
    }
    // Each callback may replace the parameter table or effect.
    if (ParameterHandle(shader, DefaultParameter::BlendState) != nullptr) {
        AlphaState::ResetCachedDefaults();
        void* const handle = ParameterHandle(shader, DefaultParameter::BlendState);
        platform::render::MaterialSetIntArray(static_cast<::nfs::platform::render::Material*>(ShaderEffect(shader)),static_cast<::nfs::platform::render::MaterialParameter*>(handle),
            AlphaState::CachedWords(), AlphaState::kCachedWordCount);
    }
    if (void* const handle = ParameterHandle(shader, DefaultParameter::MinificationFilter)) {
        const unsigned filter = SupportedFilter(DeviceResources::VolatileCapabilities().minAnisotropy);
        platform::render::MaterialSetInt(static_cast<::nfs::platform::render::Material*>(ShaderEffect(shader)),static_cast<::nfs::platform::render::MaterialParameter*>(handle), filter);
    }
    if (void* const handle = ParameterHandle(shader, DefaultParameter::MagnificationFilter)) {
        const unsigned filter = SupportedFilter(DeviceResources::VolatileCapabilities().magAnisotropy);
        platform::render::MaterialSetInt(static_cast<::nfs::platform::render::Material*>(ShaderEffect(shader)),static_cast<::nfs::platform::render::MaterialParameter*>(handle), filter);
    }
    if (void* const handle = ParameterHandle(shader, DefaultParameter::MipFilter)) {
        const unsigned value = (Global<unsigned>(NFS_AT(data_00901818)) != 0 ? 1 : 0) + 1;
        platform::render::MaterialSetInt(static_cast<::nfs::platform::render::Material*>(ShaderEffect(shader)),static_cast<::nfs::platform::render::MaterialParameter*>(handle), value);
    }
    if (void* const handle = ParameterHandle(shader, DefaultParameter::FogEnabled)) {
        platform::render::MaterialSetInt(static_cast<::nfs::platform::render::Material*>(ShaderEffect(shader)),static_cast<::nfs::platform::render::MaterialParameter*>(handle), 1);
    }
    if (void* const handle = ParameterHandle(shader, DefaultParameter::Anisotropy)) {
        const unsigned filtering = Global<unsigned>(NFS_AT(data_00901818));
        void* const effect = ShaderEffect(shader);
        const unsigned maximum = filtering == 2 ? DeviceResources::VolatileCapabilities().maxAnisotropy : 1;
        platform::render::MaterialSetInt(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(handle), maximum);
    }
    if (void* const handle = ParameterHandle(shader, DefaultParameter::FrontendColourWrite)) {
        platform::render::MaterialSetInt(static_cast<::nfs::platform::render::Material*>(ShaderEffect(shader)),static_cast<::nfs::platform::render::MaterialParameter*>(handle), 0xf);
    }
    if (At<unsigned>(&shader, offsetof(ShaderBase, formatIndex)) == 0xb) {
        void* const handle = ParameterHandle(shader, DefaultParameter::ColourWriteMode);
        platform::render::MaterialSetInt(static_cast<::nfs::platform::render::Material*>(ShaderEffect(shader)),static_cast<::nfs::platform::render::MaterialParameter*>(handle), 0xf);
    }
}

void ShaderResources::Release(ShaderBase& shader) {
    void* const parameters = At<void*>(&shader, offsetof(ShaderBase, params));
    At<const void*>(&shader, offsetof(ShaderBase, vptr)) =
        reinterpret_cast<const void*>(NFS_AT(rdata_008AF1F8));
    FreeStorage(parameters);

    if (void* const effect = ShaderEffect(shader); effect != nullptr) {
        platform::render::InvalidateMaterial(static_cast<::nfs::platform::render::Material*>(effect));
        platform::render::ReleaseMaterial(static_cast<platform::render::Material*>(ShaderEffect(shader)));
        At<void*>(&shader, offsetof(ShaderBase, material)) = nullptr;
    }
    if (void* const declaration = At<void*>(&shader, offsetof(ShaderBase, vertexDeclaration));
        declaration != nullptr) {
        platform::render::ReleaseObject(declaration);
        At<void*>(&shader, offsetof(ShaderBase, vertexDeclaration)) = nullptr;
    }
}

ShaderBase* ShaderResources::DeleteBorrowed(ShaderBase& shader,
                                           const volatile unsigned char& flags) {
    Release(shader);
    // The original reads the caller's flag only after all release callbacks.
    if ((flags & 1) != 0) {
        FreeStorage(&shader);
    }
    return &shader;
}

ShaderBase* ShaderResources::Delete(ShaderBase& shader, unsigned flags) {
    volatile unsigned char lowFlags = static_cast<unsigned char>(flags);
    return DeleteBorrowed(shader, lowFlags);
}

void NFS_THISCALL Shader_BindEffectParams(ShaderBase* self) {
    ShaderResources::BindParameters(*self);
}
void NFS_THISCALL PublishEffectHandles_6c5e60(void* self) {
    ShaderResources::ApplyDefaults(*static_cast<ShaderBase*>(self));
}
void NFS_THISCALL ShaderBaseDestruct(ShaderBase* self) {
    ShaderResources::Release(*self);
}

struct ShaderResourceEntries {
    static __attribute__((noinline, used)) ShaderBase* Delete(
            ShaderBase* shader, const volatile unsigned char* flags) {
        return ShaderResources::DeleteBorrowed(*shader, *flags);
    }
};

__attribute__((naked, noinline)) ShaderBase* NFS_THISCALL ShaderBase_Dtor(
        [[maybe_unused]] ShaderBase* self, [[maybe_unused]] unsigned flags) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&ShaderResourceEntries::Delete));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006c5040, nfs::render::ShaderBaseDestruct);
NFS_DIAGNOSTIC_CODE(0x006c5040, nfs::render::ShaderBaseDestruct);
NFS_BIND_CODE(0x006d5bb0, nfs::render::ShaderBase_Dtor);
NFS_DIAGNOSTIC_CODE(0x006d5bb0, nfs::render::ShaderBase_Dtor);
NFS_BIND_CODE(0x006c5500, nfs::render::Shader_BindEffectParams);
NFS_DIAGNOSTIC_CODE(0x006c5500, nfs::render::Shader_BindEffectParams);

// Equivalent plain destructor entries share the resource owner.
NFS_BIND_CODE(0x006d64a0, nfs::render::ShaderBaseDestruct);
NFS_DIAGNOSTIC_CODE(0x006d64a0, nfs::render::ShaderBaseDestruct);
NFS_BIND_CODE(0x006d6510, nfs::render::ShaderBaseDestruct);
NFS_DIAGNOSTIC_CODE(0x006d6510, nfs::render::ShaderBaseDestruct);
NFS_BIND_CODE(0x006d6580, nfs::render::ShaderBaseDestruct);
NFS_DIAGNOSTIC_CODE(0x006d6580, nfs::render::ShaderBaseDestruct);
NFS_BIND_CODE(0x006d65f0, nfs::render::ShaderBaseDestruct);
NFS_DIAGNOSTIC_CODE(0x006d65f0, nfs::render::ShaderBaseDestruct);
NFS_BIND_CODE(0x006d6660, nfs::render::ShaderBaseDestruct);
NFS_DIAGNOSTIC_CODE(0x006d6660, nfs::render::ShaderBaseDestruct);
NFS_BIND_CODE(0x006d66d0, nfs::render::ShaderBaseDestruct);
NFS_DIAGNOSTIC_CODE(0x006d66d0, nfs::render::ShaderBaseDestruct);
NFS_BIND_CODE(0x006d6740, nfs::render::ShaderBaseDestruct);
NFS_DIAGNOSTIC_CODE(0x006d6740, nfs::render::ShaderBaseDestruct);
NFS_BIND_CODE(0x006d67b0, nfs::render::ShaderBaseDestruct);
NFS_DIAGNOSTIC_CODE(0x006d67b0, nfs::render::ShaderBaseDestruct);
NFS_BIND_CODE(0x006d6820, nfs::render::ShaderBaseDestruct);
NFS_DIAGNOSTIC_CODE(0x006d6820, nfs::render::ShaderBaseDestruct);
NFS_BIND_CODE(0x006d6890, nfs::render::ShaderBaseDestruct);
NFS_DIAGNOSTIC_CODE(0x006d6890, nfs::render::ShaderBaseDestruct);
NFS_BIND_CODE(0x006d6900, nfs::render::ShaderBaseDestruct);
NFS_DIAGNOSTIC_CODE(0x006d6900, nfs::render::ShaderBaseDestruct);
NFS_BIND_CODE(0x006d6970, nfs::render::ShaderBaseDestruct);
NFS_DIAGNOSTIC_CODE(0x006d6970, nfs::render::ShaderBaseDestruct);
NFS_BIND_CODE(0x006d69e0, nfs::render::ShaderBaseDestruct);
NFS_DIAGNOSTIC_CODE(0x006d69e0, nfs::render::ShaderBaseDestruct);
NFS_BIND_CODE(0x006d6a50, nfs::render::ShaderBaseDestruct);
NFS_DIAGNOSTIC_CODE(0x006d6a50, nfs::render::ShaderBaseDestruct);

NFS_BIND_CODE(0x006d6480,
    nfs::memory::DeleteOwnedStorage<0x006d6480, &nfs::render::ShaderBaseDestruct>);
NFS_DIAGNOSTIC_CODE(0x006d6480,
    nfs::memory::DeleteOwnedStorage<0x006d6480, &nfs::render::ShaderBaseDestruct>);
NFS_BIND_CODE(0x006d64f0,
    nfs::memory::DeleteOwnedStorage<0x006d64f0, &nfs::render::ShaderBaseDestruct>);
NFS_DIAGNOSTIC_CODE(0x006d64f0,
    nfs::memory::DeleteOwnedStorage<0x006d64f0, &nfs::render::ShaderBaseDestruct>);
NFS_BIND_CODE(0x006d6560,
    nfs::memory::DeleteOwnedStorage<0x006d6560, &nfs::render::ShaderBaseDestruct>);
NFS_DIAGNOSTIC_CODE(0x006d6560,
    nfs::memory::DeleteOwnedStorage<0x006d6560, &nfs::render::ShaderBaseDestruct>);
NFS_BIND_CODE(0x006d65d0,
    nfs::memory::DeleteOwnedStorage<0x006d65d0, &nfs::render::ShaderBaseDestruct>);
NFS_DIAGNOSTIC_CODE(0x006d65d0,
    nfs::memory::DeleteOwnedStorage<0x006d65d0, &nfs::render::ShaderBaseDestruct>);
NFS_BIND_CODE(0x006d6640,
    nfs::memory::DeleteOwnedStorage<0x006d6640, &nfs::render::ShaderBaseDestruct>);
NFS_DIAGNOSTIC_CODE(0x006d6640,
    nfs::memory::DeleteOwnedStorage<0x006d6640, &nfs::render::ShaderBaseDestruct>);
NFS_BIND_CODE(0x006d66b0,
    nfs::memory::DeleteOwnedStorage<0x006d66b0, &nfs::render::ShaderBaseDestruct>);
NFS_DIAGNOSTIC_CODE(0x006d66b0,
    nfs::memory::DeleteOwnedStorage<0x006d66b0, &nfs::render::ShaderBaseDestruct>);
NFS_BIND_CODE(0x006d6720,
    nfs::memory::DeleteOwnedStorage<0x006d6720, &nfs::render::ShaderBaseDestruct>);
NFS_DIAGNOSTIC_CODE(0x006d6720,
    nfs::memory::DeleteOwnedStorage<0x006d6720, &nfs::render::ShaderBaseDestruct>);
NFS_BIND_CODE(0x006d6790,
    nfs::memory::DeleteOwnedStorage<0x006d6790, &nfs::render::ShaderBaseDestruct>);
NFS_DIAGNOSTIC_CODE(0x006d6790,
    nfs::memory::DeleteOwnedStorage<0x006d6790, &nfs::render::ShaderBaseDestruct>);
NFS_BIND_CODE(0x006d6800,
    nfs::memory::DeleteOwnedStorage<0x006d6800, &nfs::render::ShaderBaseDestruct>);
NFS_DIAGNOSTIC_CODE(0x006d6800,
    nfs::memory::DeleteOwnedStorage<0x006d6800, &nfs::render::ShaderBaseDestruct>);
NFS_BIND_CODE(0x006d6870,
    nfs::memory::DeleteOwnedStorage<0x006d6870, &nfs::render::ShaderBaseDestruct>);
NFS_DIAGNOSTIC_CODE(0x006d6870,
    nfs::memory::DeleteOwnedStorage<0x006d6870, &nfs::render::ShaderBaseDestruct>);
NFS_BIND_CODE(0x006d68e0,
    nfs::memory::DeleteOwnedStorage<0x006d68e0, &nfs::render::ShaderBaseDestruct>);
NFS_DIAGNOSTIC_CODE(0x006d68e0,
    nfs::memory::DeleteOwnedStorage<0x006d68e0, &nfs::render::ShaderBaseDestruct>);
NFS_BIND_CODE(0x006d6950,
    nfs::memory::DeleteOwnedStorage<0x006d6950, &nfs::render::ShaderBaseDestruct>);
NFS_DIAGNOSTIC_CODE(0x006d6950,
    nfs::memory::DeleteOwnedStorage<0x006d6950, &nfs::render::ShaderBaseDestruct>);
NFS_BIND_CODE(0x006d69c0,
    nfs::memory::DeleteOwnedStorage<0x006d69c0, &nfs::render::ShaderBaseDestruct>);
NFS_DIAGNOSTIC_CODE(0x006d69c0,
    nfs::memory::DeleteOwnedStorage<0x006d69c0, &nfs::render::ShaderBaseDestruct>);
NFS_BIND_CODE(0x006d6a30,
    nfs::memory::DeleteOwnedStorage<0x006d6a30, &nfs::render::ShaderBaseDestruct>);
NFS_DIAGNOSTIC_CODE(0x006d6a30,
    nfs::memory::DeleteOwnedStorage<0x006d6a30, &nfs::render::ShaderBaseDestruct>);

NFS_BIND_CODE(0x006c5e60, nfs::render::PublishEffectHandles_6c5e60);
NFS_DIAGNOSTIC_CODE(0x006c5e60, nfs::render::PublishEffectHandles_6c5e60);
