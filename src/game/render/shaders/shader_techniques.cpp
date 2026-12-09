#include "platform/render/materials.h"
#include "platform/render/resources.h"
#include "game/render/original_data/render_historical_records.h"
#include "game/render/shaders/shader_techniques.h"
#include "game/render/device/render_settings_policy.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/shaders/shader_catalog.h"
#include "game/render/shaders/shader_resources.h"
#include "game/render/device/resources.h"
#include "game/render/shaders/shader_types.h"
#include "platform/render.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>
#include <cstdint>

namespace nfs::str { int Compare(const char*, const char*); }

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
unsigned char TableByte(unsigned address) {
    return *reinterpret_cast<const volatile unsigned char*>(address);
}
// Vertex format words belong to the mesh asset loader. The GPU sees native
// attributes and explicit semantics, with no SDK declaration record or sentinel.
constexpr unsigned kElementRoom = 14u;
constexpr unsigned kEndOfRecord = 8u;
constexpr unsigned kSemantic[] = {0, 3, 10, 5, 5, 5, 5, 1, 2, 6};
constexpr unsigned kSemanticIndex[] = {0, 0, 0, 0, 1, 2, 3, 0, 0, 0};
constexpr unsigned kTypeBytes[] = {4, 8, 12, 16, 4, 0, 0, 0};

unsigned FindTechnique(void* shader, unsigned index) {
    void* const fx = At<void*>(shader, __builtin_offsetof(ShaderBase, material));
    return reinterpret_cast<unsigned>(::nfs::platform::render::TechniqueAt(static_cast<::nfs::platform::render::Material*>(fx), index));
}

void SetTechnique(void* shader, unsigned handle) {
    void* const fx = At<void*>(shader, __builtin_offsetof(ShaderBase, material));
    ::nfs::platform::render::SelectTechnique(static_cast<::nfs::platform::render::Material*>(fx),static_cast<::nfs::platform::render::MaterialTechnique*>(reinterpret_cast<void*>(handle)));
}

}  // namespace

bool ShaderTechniques::UsesDetailLevels(unsigned kind) {
    return kind <= 0x12 && ((0x4003bu >> kind) & 1u) != 0;
}

unsigned ShaderTechniques::CreateProfileDeclaration(ShaderBase& shader,unsigned format) {
    return BuildDeclaration(shader,format);
}

unsigned ShaderTechniques::BuildDeclaration(ShaderBase& object, unsigned format) {
    void* const self = &object;
    const unsigned* entry = ShaderCatalog::DeclarationWords(format);
    ::nfs::platform::render::VertexElement elements[kElementRoom]{};
    unsigned count = 0;
    unsigned placed = 0;
    while (entry[0] != kEndOfRecord && count < kElementRoom) {
        const unsigned type = entry[0];
        const unsigned usage = entry[1];
        auto& element = elements[count];
        auto& attribute = element.attribute;
        attribute.stream = 0;
        attribute.offset = placed;
        attribute.location = count;
        attribute.components = type == 4 ? 4 : type + 1;
        attribute.type = type == 4
            ? ::nfs::platform::render::gpu::VertexAttribute::Type::Byte
            : ::nfs::platform::render::gpu::VertexAttribute::Type::Float;
        attribute.normalized = type == 4;
        attribute.bgra = type == 4;
        element.semantic = kSemantic[usage];
        element.semanticIndex = kSemanticIndex[usage];
        placed += kTypeBytes[type];
        entry += 2;
        ++count;
    }
    void* const renderer = Global<void*>(NFS_AT(bss_00982BDC));
    ::nfs::platform::render::CreateVertexDeclaration(renderer, {elements, count},
        reinterpret_cast<void**>(static_cast<unsigned char*>(self)
            + offsetof(ShaderBase, vertexDeclaration)));

    return placed;
}

void ShaderTechniques::RebuildMaterial(ShaderBase& object) {
    void* const self = &object;

    void* const held = At<void*>(self, offsetof(ShaderBase, material));
    if (held != nullptr) {
        ::nfs::platform::render::InvalidateMaterial(static_cast<::nfs::platform::render::Material*>(held));
        void* const again = At<void*>(self, offsetof(ShaderBase, material));
        ::nfs::platform::render::ReleaseMaterial(static_cast<::nfs::platform::render::Material*>(again));
        At<void*>(self, offsetof(ShaderBase, material)) = nullptr;
    }
    const unsigned index = At<unsigned>(self, offsetof(ShaderBase, formatIndex));
    ::nfs::platform::render::CreateMaterial(
        Global<void*>(NFS_AT(bss_00982BDC)), ShaderCatalog::MaterialName(index),
        Global<::nfs::platform::render::SharedMaterialParameters*>(NFS_AT(bss_00982C84)),
        reinterpret_cast<::nfs::platform::render::Material**>(
            static_cast<unsigned char*>(self) + offsetof(ShaderBase, material)));
    ShaderResources::BindParameters(*static_cast<ShaderBase*>(self));
    ShaderResources::ApplyDefaults(object);
}

void ShaderTechniques::BuildBorrowed(ShaderBase& object, const volatile unsigned& format) {
    void* const self = &object;
    void* effect = At<void*>(self, offsetof(ShaderBase, material));
    if (effect != nullptr) {
        ::nfs::platform::render::ReleaseMaterial(static_cast<::nfs::platform::render::Material*>(effect));
        At<void*>(self, offsetof(ShaderBase, material)) = nullptr;
    }

    // The adapter as it stands on the way in. The quirk block inside the walk
    // reads the same two cells again; the original keeps both readings and so
    // does this.
    const unsigned enteredDevice = DeviceResources::VolatileAdapterIdentity().deviceId;
    const unsigned enteredVendor = DeviceResources::VolatileAdapterIdentity().vendorId;

    const unsigned initialFormat = format;
    ::nfs::StoreWord(self, offsetof(ShaderBase, formatIndex), initialFormat);
    const unsigned placed = BuildDeclaration(object, initialFormat);
    ::nfs::StoreWord(self, offsetof(ShaderBase, vertexStride), placed);
    RebuildMaterial(object);

    effect = At<void*>(self, offsetof(ShaderBase, material));
    ::nfs::StoreWord(self, offsetof(ShaderBase, technique), 0u);
    const unsigned techniqueCount = ::nfs::platform::render::TechniqueCount(
        static_cast<::nfs::platform::render::Material*>(effect));
    for (unsigned index = 0; index < techniqueCount; ++index) {
        auto* owner = At<::nfs::platform::render::Material*>(self, offsetof(ShaderBase, material));
        auto* const technique = ::nfs::platform::render::TechniqueAt(owner, index);
        if (technique == nullptr) continue;
        const int shaderLevel = ::nfs::platform::render::TechniqueQuality(technique);
        const int shadowLevel = ::nfs::platform::render::TechniqueShadowQuality(technique);

        const int cap = Global<int>(NFS_AT(data_008FAD24));
        if (cap != -1 && cap < shaderLevel) {
            continue;
        }

        const unsigned vendor = DeviceResources::VolatileAdapterIdentity().vendorId;
        bool refused = false;
        if (vendor == 0x10deu) {
            if (!DeviceResources::VolatileCapabilities().advancedMaterials) {
                const unsigned device = DeviceResources::VolatileAdapterIdentity().deviceId;
                if (device != 0x330u && device != 0x331u &&
                    device != 0x332u && device != 0x333u &&
                    device != 0x334u &&
                    TableByte(NFS_AT(data_008FAD9C)) != 0) {
                    refused = shaderLevel > 1;
                }
            }
        } else if (vendor == 0x8086u) {
            const unsigned device = DeviceResources::VolatileAdapterIdentity().deviceId;
            if (device == 0x2772u || device == 0x2582u) {
                refused = shaderLevel > 0;
            }
        }
        if (refused) {
            continue;
        }

        const int numbered = static_cast<int>(index);
        const unsigned currentFormat = format;
        if (currentFormat == 1u) {
            if (enteredVendor == 0x1039u) {
                if (numbered < 3) {
                    continue;
                }
            } else if (enteredVendor == 0x8086u &&
                       enteredDevice == 0x2572u) {
                if (numbered < 3) {
                    continue;
                }
            }
        } else if (currentFormat == 4u) {
            if (enteredVendor == 0x102bu && index == 0) {
                continue;
            }
        } else if (currentFormat == 0xbu) {
            if (enteredVendor == 0x1039u && index == 0) {
                continue;
            }
        }

        owner = At<::nfs::platform::render::Material*>(self, offsetof(ShaderBase, material));
        if (::nfs::platform::render::ValidateMaterialTechnique(static_cast<::nfs::platform::render::Material*>(owner),static_cast<::nfs::platform::render::MaterialTechnique*>(technique)) != 0) {
            continue;
        }

        const unsigned kind = At<unsigned>(self, offsetof(ShaderBase, formatIndex));
        if (UsesDetailLevels(kind)) {
            int slot = shadowLevel;
            if (shadowLevel == 0) {
                if (At<int>(self, offsetof(ShaderBase, shaderLevels)) >= shaderLevel) {
                    continue;
                }
                ::nfs::StoreWord(self, offsetof(ShaderBase, shaderLevels), shaderLevel);
                ::nfs::StoreWord(self, offsetof(ShaderBase, techniqueIndices), index);
            } else {
                const int mode = Global<int>(NFS_AT(bss_00982C08));
                bool filed = true;
                if (mode == 1) {
                    if (slot >= 4) {
                        continue;
                    }
                } else if (mode == 2) {
                    if (slot >= 4) {
                        slot -= 3;
                    } else if (slot > 0) {
                        continue;
                    }
                } else {
                    if (slot > 0) {
                        continue;
                    }
                    filed = false;
                }
                const unsigned step = static_cast<unsigned>(slot) * 4u;
                if (filed && At<int>(self, offsetof(ShaderBase, shaderLevels) + step) < shaderLevel) {
                    ::nfs::StoreWord(self, offsetof(ShaderBase, shaderLevels) + step, shaderLevel);
                    ::nfs::StoreWord(self, offsetof(ShaderBase, techniqueIndices) + step, index);
                }
            }

            if (slot > At<int>(self, offsetof(ShaderBase, maximumDetailLevel))) {
                ::nfs::StoreWord(self, offsetof(ShaderBase, maximumDetailLevel), slot);
            }
            ::nfs::StoreWord(self, offsetof(ShaderBase, technique), technique);
            ::nfs::StoreWord(self, offsetof(ShaderBase, techniqueIndex), index);
            At<unsigned char>(self, offsetof(ShaderBase, usesShaderProgram)) = 1;
            continue;
        }

        const int standing = At<int>(self, offsetof(ShaderBase, shaderLevels));
        if (standing != -1 && shaderLevel <= standing) {
            continue;
        }

        At<unsigned char>(self, offsetof(ShaderBase, usesShaderProgram)) =
            static_cast<unsigned char>(shaderLevel > 0 ? 1 : 0);
        owner = At<::nfs::platform::render::Material*>(self, offsetof(ShaderBase, material));
        ::nfs::StoreWord(self, offsetof(ShaderBase, shaderLevels), shaderLevel);
        ::nfs::StoreWord(self, offsetof(ShaderBase, techniqueIndex), index);
        ::nfs::StoreWord(self, offsetof(ShaderBase, technique), technique);

        ::nfs::StoreWord(self, offsetof(ShaderBase, passCount),
            ::nfs::platform::render::TechniquePassCount(technique));
        return;
    }
}

void ShaderTechniques::SelectAll() {
    if (Global<unsigned>(NFS_AT(bss_00982C84)) == 0u) {
        ::nfs::platform::render::CreateSharedMaterialParameters(
            reinterpret_cast<::nfs::platform::render::SharedMaterialParameters**>(NFS_AT(bss_00982C84)));
    }
    for (unsigned slot = 0; slot < ShaderRegistry::SlotCount; ++slot) {
        void* const shader = ShaderRegistry::ReadVolatile(slot);
        unsigned char* const at = static_cast<unsigned char*>(shader);
        if (At<void*>(at, __builtin_offsetof(ShaderBase, material)) == nullptr) {
            RebuildMaterial(*static_cast<ShaderBase*>(shader));
        }

        if (UsesDetailLevels(At<unsigned>(at, __builtin_offsetof(ShaderBase, formatIndex)))) {
            int level = Global<int>(NFS_AT(bss_00982C3C));
            while (level >= 0 &&
                   At<int>(at, offsetof(ShaderBase, techniqueIndices) + static_cast<unsigned>(level) * 4) ==
                       -1) {
                --level;
            }
            if (level < 0) {
                At<unsigned>(at, offsetof(ShaderBase, technique)) = 0u;
            } else {
                const unsigned lane = static_cast<unsigned>(level);
                const unsigned index = At<unsigned>(at, offsetof(ShaderBase, techniqueIndices) + lane * 4);
                At<unsigned>(at, offsetof(ShaderBase, techniqueIndex)) = index;
                const unsigned handle = FindTechnique(shader, index);
                At<unsigned>(at, offsetof(ShaderBase, technique)) = handle;
                At<unsigned char>(at, offsetof(ShaderBase, usesShaderProgram)) =
                    At<int>(at, offsetof(ShaderBase, shaderLevels) + lane * 4) > 0 ? 1 : 0;
                At<int>(at, offsetof(ShaderBase, selectedDetailLevel)) = level;
                SetTechnique(shader, handle);
            }
        } else if (At<unsigned>(at, offsetof(ShaderBase, technique)) != 0u) {
            const unsigned handle =
                FindTechnique(shader, At<unsigned>(at, offsetof(ShaderBase, techniqueIndex)));
            At<unsigned>(at, offsetof(ShaderBase, technique)) = handle;
            SetTechnique(shader, handle);
        }

        const unsigned kind = At<unsigned>(at, __builtin_offsetof(ShaderBase, formatIndex));
        if (!UsesDetailLevels(kind)) {
            continue;
        }
        auto* const selected = At<::nfs::platform::render::MaterialTechnique*>(
            at, offsetof(ShaderBase, technique));
        if (selected == nullptr) continue;
        At<unsigned>(at, offsetof(ShaderBase, passCount)) =
            ::nfs::platform::render::TechniquePassCount(selected);
        if (At<unsigned>(at, __builtin_offsetof(ShaderBase, formatIndex)) == 4u &&
            ::nfs::str::Compare(
                ::nfs::platform::render::TechniqueName(selected), reinterpret_cast<const char*>(NFS_AT(fixedNoEnvironmentCarTechnique))) ==
                0) {
            RenderSettingsPolicy::CarEnvironmentMapLimit() = 0;
            Global<unsigned>(NFS_AT(data_009017B8)) = 0u;
            Global<unsigned>(NFS_AT(data_00901844)) = 0u;
        }
    }
}

void ShaderTechniques::Build(ShaderBase& shader, unsigned format) {
    volatile unsigned formatArgument = format;
    BuildBorrowed(shader, formatArgument);
}

struct ShaderTechniqueEntries {
    static __attribute__((noinline, used)) void Build(ShaderBase* shader, const volatile unsigned* format) {
        ShaderTechniques::BuildBorrowed(*shader, *format);
    }
};

__attribute__((naked, noinline)) void NFS_THISCALL SelectTechnique_6d5c10(
        [[maybe_unused]] void* self, [[maybe_unused]] unsigned format) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&ShaderTechniqueEntries::Build));
}
void NFS_THISCALL RemakeEffect_6c6080(void* self) {
    ShaderTechniques::RebuildMaterial(*static_cast<ShaderBase*>(self));
}
void Select_6d7500() { ShaderTechniques::SelectAll(); }
bool KindTableAnswer_6c5e20(void* record) {
    return ShaderTechniques::UsesDetailLevels(At<unsigned>(record, offsetof(ShaderBase, formatIndex)));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006d5c10, nfs::render::SelectTechnique_6d5c10);
NFS_DIAGNOSTIC_CODE(0x006d5c10, nfs::render::SelectTechnique_6d5c10);
NFS_BIND_CODE(0x006c6080, nfs::render::RemakeEffect_6c6080);
NFS_DIAGNOSTIC_CODE(0x006c6080, nfs::render::RemakeEffect_6c6080);

NFS_BIND_CODE(0x006d7500, nfs::render::Select_6d7500);
NFS_DIAGNOSTIC_CODE(0x006d7500, nfs::render::Select_6d7500);
NFS_BIND_CODE(0x006c5e20, nfs::render::KindTableAnswer_6c5e20);
NFS_DIAGNOSTIC_CODE(0x006c5e20, nfs::render::KindTableAnswer_6c5e20);
