#include "platform/render/materials.h"
#include "game/render/shaders/shader_parameters.h"
#include "game/render/shaders/shader_techniques.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/device/resources.h"
#include "game/render/shaders/shader_resources.h"
#include "game/render/shaders/shader_types.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::str { unsigned Hash(const char* text); }
namespace nfs::render {

constinit RenderShaderTextureState shader_texture_state::storage{};

namespace {
template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
template<class T> volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}
void* ShaderEffect(ShaderBase* shader) {
    return At<void*>(shader, offsetof(ShaderBase, material));
}
void ClearEffect(ShaderBase* shader) {
    At<void*>(shader, offsetof(ShaderBase, material)) = nullptr;
}

// Index-to-vtable mapping from native 0x006D6424/0x006D645C.
const unsigned kClassVtable[ShaderRegistry::SlotCount] = {
    NFS_AT(rdata_008AF1F8, 0xc),  // [ 0] Shader00
    NFS_AT(rdata_008AF1F8, 0x3c),  // [ 1] Shader04
    NFS_AT(rdata_008AF1F8, 0x48),  // [ 2] Shader05
    NFS_AT(rdata_008AF1F8, 0xc),  // [ 3] Shader00
    NFS_AT(rdata_008AF1F8, 0x54),  // [ 4] Shader06
    NFS_AT(rdata_008AF1F8, 0x30),  // [ 5] Shader03
    NFS_AT(rdata_008AF1F8, 0xc),  // [ 6] Shader00
    NFS_AT(rdata_008AF1F8, 0xc),  // [ 7] Shader00
    NFS_AT(rdata_008AF1F8, 0xc),  // [ 8] Shader00
    NFS_AT(rdata_008AF1F8, 0x18),  // [ 9] Shader01
    NFS_AT(rdata_008AF1F8, 0x18),  // [10] Shader01
    NFS_AT(rdata_008AF1F8, 0x6c),  // [11] Shader08
    NFS_AT(rdata_008AF1F8, 0x6c),  // [12] Shader08
    NFS_AT(rdata_008AF1F8, 0x78),  // [13] Shader09
    NFS_AT(rdata_008AF1F8, 0xc),  // [14] Shader00
    NFS_AT(rdata_008AF1F8, 0xc),  // [15] Shader00
    NFS_AT(rdata_008AF1F8, 0x78),  // [16] Shader09
    NFS_AT(rdata_008AF1F8, 0x18),  // [17] Shader01
    NFS_AT(rdata_008AF1F8, 0xc),  // [18] Shader00
    NFS_AT(rdata_008AF1F8, 0x24),  // [19] Shader02
    NFS_AT(rdata_008AF1F8, 0x84),  // [20] Shader10
    NFS_AT(rdata_008AF1F8, 0x90),  // [21] Shader11
    NFS_AT(rdata_008AF1F8, 0x9c),  // [22] Shader12
    NFS_AT(rdata_008AF1F8, 0x60),  // [23] Shader07
    NFS_AT(rdata_008AF1F8, 0xa8),  // [24] Shader13
    NFS_AT(rdata_008AF1F8, 0xa8),  // [25] Shader13
    NFS_AT(rdata_008AF1F8, 0xa8),  // [26] Shader13
    NFS_AT(rdata_008AF1F8, 0xa8),  // [27] Shader13
    NFS_AT(rdata_008AF1F8, 0xa8),  // [28] Shader13
    NFS_AT(rdata_008AF1F8, 0xa8),  // [29] Shader13
    NFS_AT(rdata_008AF1F8, 0xc),  // [30] Shader00
};
}

struct ShaderRegistry::Construction {
    ShaderBase* storage;
    unsigned classVtable;
    ShaderBase* result;
};

void ShaderRegistry::ConstructShader(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    if (construction.storage != nullptr) {
        ShaderParameters::Initialize(*construction.storage);
        At<const void*>(construction.storage, offsetof(ShaderBase, vptr)) =
            reinterpret_cast<const void*>(construction.classVtable);
    }
    construction.result = construction.storage;
    construction.storage = nullptr;
}

void ShaderRegistry::ReleaseUnbuiltShader(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    if (construction.storage != nullptr) {
        ::nfs::memory::runtime::Release(construction.storage);
    }
}

ShaderBase* ShaderRegistry::CreateShader(unsigned index) {
    auto* const storage = static_cast<ShaderBase*>(memory::runtime::Allocate(sizeof(ShaderBase)));
    Construction construction{storage, kClassVtable[index], nullptr};
    // Native's fourteen unwind states all free only the current raw block.
    // Deactivate this cleanup before publishing the completed shader.
    platform::RunWithRuntimeCleanup(ConstructShader, ReleaseUnbuiltShader, &construction);
    return construction.result;
}

void ShaderRegistry::Initialize() {
    Global<unsigned>(NFS_AT(bss_00982C88)) =
        str::Hash(reinterpret_cast<const char*>(NFS_AT(rdata_008AEBFC)));
    platform::render::DeviceCapabilities(Global<void*>(NFS_AT(bss_00982BDC)),
                                         &DeviceResources::Capabilities());
    const auto& features = DeviceResources::VolatileCapabilities();
    int wanted = 0;
    Global<int>(NFS_AT(data_009018A0)) = wanted;
    if (features.linearMipmaps) {
        wanted = 1;
        Global<int>(NFS_AT(data_009018A0)) = wanted;
    }
    if (features.minAnisotropy) {
        ++wanted;
        Global<int>(NFS_AT(data_009018A0)) = wanted;
    }
    if (Global<int>(NFS_AT(data_00901818)) > wanted) {
        Global<int>(NFS_AT(data_00901818)) = wanted;
    }
    for (unsigned index = 0; index < ShaderRegistry::SlotCount; ++index) {
        VolatileCell(index) = CreateShader(index);
    }
    platform::render::DeviceCapabilities(Global<void*>(NFS_AT(bss_00982BDC)),
                                         &DeviceResources::Capabilities());
    const unsigned adapter = Global<unsigned>(NFS_AT(bss_00982C14));
    void* const api = Global<void*>(NFS_AT(bss_00982BD8));
    platform::render::QueryAdapter(api, adapter, &DeviceResources::AdapterIdentity());
    platform::render::CreateSharedMaterialParameters(
        reinterpret_cast<platform::render::SharedMaterialParameters**>(NFS_AT(bss_00982C84)));
    for (unsigned index = 0; index < ShaderRegistry::SlotCount; ++index) {
        ShaderTechniques::Build(*VolatileCell(index), index);
    }
    Global<unsigned char>(NFS_AT(bss_00982C7C)) = 1;
    ReleaseInitialEffects();
    ReleasePool();
}

void ShaderRegistry::ReleasePool() {
    if (void* const pool = Global<void*>(NFS_AT(bss_00982C84)); pool != nullptr) {
        platform::render::ReleaseSharedMaterialParameters(
            static_cast<platform::render::SharedMaterialParameters*>(pool));
        Global<void*>(NFS_AT(bss_00982C84)) = nullptr;
    }
}

void ShaderRegistry::ReleaseInitialEffects() {
    for (unsigned index = 0; index < ShaderRegistry::SlotCount; ++index) {
        platform::render::InvalidateMaterial(static_cast<::nfs::platform::render::Material*>(ShaderEffect(VolatileCell(index))));
        platform::render::ReleaseMaterial(static_cast<platform::render::Material*>(ShaderEffect(VolatileCell(index))));
        ClearEffect(VolatileCell(index));
    }
}

void ShaderRegistry::Destroy() {
    using DeleteFunction = void* NFS_THISCALL(void* shader, unsigned flags);
    for (unsigned index = 0; index < ShaderRegistry::SlotCount; ++index) {
        ShaderBase* const shader = VolatileCell(index);
        // Preserve the original effect read before its explicit object test.
        if (ShaderEffect(shader) == nullptr) {
            continue;
        }
        if (shader != nullptr) {
            void* const vtable = At<void*>(shader, offsetof(ShaderBase, vptr));
            At<DeleteFunction*>(vtable, 0)(shader, 1);
        }
        VolatileCell(index) = nullptr;
    }
    ReleasePool();
}

void ShaderRegistry::ReleaseEffects() {
    for (unsigned index = 0; index < ShaderRegistry::SlotCount; ++index) {
        ShaderBase* const shader = VolatileCell(index);
        void* const effect = ShaderEffect(shader);
        if (effect == nullptr) {
            continue;
        }
        platform::render::InvalidateMaterial(static_cast<::nfs::platform::render::Material*>(effect));
        platform::render::ReleaseMaterial(static_cast<platform::render::Material*>(ShaderEffect(shader)));
        ClearEffect(shader);
    }
    ReleasePool();
}

void ShaderRegistry::NotifyLostDevice() {
    for (unsigned index = 0; index < ShaderRegistry::SlotCount; ++index) {
        platform::render::InvalidateMaterial(static_cast<::nfs::platform::render::Material*>(ShaderEffect(VolatileCell(index))));
    }
}

void ShaderRegistry::ResetEffects() {
    for (unsigned index = 0; index < ShaderRegistry::SlotCount; ++index) {
        platform::render::InvalidateMaterial(static_cast<::nfs::platform::render::Material*>(ShaderEffect(VolatileCell(index))));
        ShaderResources::BindParameters(*VolatileCell(index));
    }
}

void Shader_Factory() { ShaderRegistry::Initialize(); }
void DeleteShaders_6c5d20() { ShaderRegistry::Destroy(); }
void LoseAllEffects_6c5d70() { ShaderRegistry::NotifyLostDevice(); }
void LoseShaderEffects_6c5da0() { ShaderRegistry::ReleaseEffects(); }
void ResetAllEffects_6c5df0() { ShaderRegistry::ResetEffects(); }

unsigned char FirstPostprocessTextureIsSet() {
    // The original replaces AL and leaves the upper bytes of the loaded pointer in EAX.
    unsigned result;
    asm("movl %[texture], %[result]\n\t"
        "testl %[result], %[result]\n\t"
        "setne %b[result]"
        : [result] "=a"(result)
        : [texture] "m"(shader_texture_state::Get().texturesWithPredecessor[1])
        : "cc");
    return static_cast<unsigned char>(result);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006c2a70, nfs::render::FirstPostprocessTextureIsSet);
NFS_DIAGNOSTIC_CODE(0x006c2a70, nfs::render::FirstPostprocessTextureIsSet);

NFS_BIND_CODE(0x006d6000, nfs::render::Shader_Factory);
NFS_DIAGNOSTIC_CODE(0x006d6000, nfs::render::Shader_Factory);
NFS_BIND_CODE(0x006c5d20, nfs::render::DeleteShaders_6c5d20);
NFS_DIAGNOSTIC_CODE(0x006c5d20, nfs::render::DeleteShaders_6c5d20);
NFS_BIND_CODE(0x006c5d70, nfs::render::LoseAllEffects_6c5d70);
NFS_DIAGNOSTIC_CODE(0x006c5d70, nfs::render::LoseAllEffects_6c5d70);
NFS_BIND_CODE(0x006c5da0, nfs::render::LoseShaderEffects_6c5da0);
NFS_DIAGNOSTIC_CODE(0x006c5da0, nfs::render::LoseShaderEffects_6c5da0);
NFS_BIND_CODE(0x006c5df0, nfs::render::ResetAllEffects_6c5df0);
NFS_DIAGNOSTIC_CODE(0x006c5df0, nfs::render::ResetAllEffects_6c5df0);
