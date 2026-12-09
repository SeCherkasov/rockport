#include "game/render/shaders/shader_catalog.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>
#include <cstdint>

namespace nfs { unsigned HashString(const char* text); }
namespace nfs::hash { unsigned long long Hash64String(const char* text); }

namespace nfs::render {
namespace {
struct ShaderFormat {
    const void* name;
    unsigned declarationWords[32];
    const void* unk_84;
    const char* materialName;
    unsigned unk_8c;
};
static_assert(sizeof(ShaderFormat) == 0x90);
static_assert(offsetof(ShaderFormat, declarationWords) == 0x04);
static_assert(offsetof(ShaderFormat, unk_84) == 0x84);
static_assert(offsetof(ShaderFormat, materialName) == 0x88);
static_assert(offsetof(ShaderFormat, unk_8c) == 0x8c);
constexpr unsigned kFormatCount = 31;

constexpr const void* kWorldShaderName = copy::raw::rdata_008AE7E4;
constexpr const void* kWorldShaderEffectPath = copy::raw::rdata_008AE7D4;

alignas(16) constinit ShaderFormat shaderFormats[kFormatCount] = {
    {
        kWorldShaderName,
        {
            0x2u, 0x0u, 0x2u, 0x1u, 0x4u, 0x2u, 0x1u, 0x3u, 0x8u, 0xau,
        },
        kWorldShaderEffectPath, "world", 0u,
    },
    {
        copy::raw::rdata_008AE7B0,
        {
            0x2u, 0x0u, 0x2u, 0x1u, 0x4u, 0x2u, 0x1u, 0x3u, 0x1u, 0x4u,
            0x3u, 0x9u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE79C, "worldreflect", 1u,
    },
    {
        copy::raw::rdata_008AE778,
        {
            0x2u, 0x0u, 0x2u, 0x1u, 0x4u, 0x2u, 0x1u, 0x3u, 0x2u, 0x7u,
            0x2u, 0x8u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE764, "worldbone", 1u,
    },
    {
        copy::raw::rdata_008AE740,
        {
            0x2u, 0x0u, 0x2u, 0x1u, 0x4u, 0x2u, 0x1u, 0x3u, 0x1u, 0x4u,
            0x3u, 0x9u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE728, "worldnormalmap", 0u,
    },
    {
        copy::raw::rdata_008AE704,
        {
            0x2u, 0x0u, 0x2u, 0x1u, 0x4u, 0x2u, 0x1u, 0x3u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE6F8, "car", 1u,
    },
    {
        copy::raw::rdata_008AE6DC,
        {
            0x2u, 0x0u, 0x2u, 0x1u, 0x4u, 0x2u, 0x1u, 0x3u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE6C8, "glossywindow", 0u,
    },
    {
        copy::raw::rdata_008AE6A4,
        {
            0x2u, 0x0u, 0x2u, 0x1u, 0x4u, 0x2u, 0x1u, 0x3u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE698, "tree", 0u,
    },
    {
        copy::raw::rdata_008AE67C,
        {
            0x2u, 0x0u, 0x4u, 0x2u, 0x1u, 0x3u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE66C, "worldmin", 0u,
    },
    {
        copy::raw::rdata_008AE648,
        {
            0x2u, 0x0u, 0x2u, 0x1u, 0x4u, 0x2u, 0x1u, 0x3u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE634, "worldnofog", 0u,
    },
    {
        copy::raw::rdata_008AE614,
        {
            0x2u, 0x0u, 0x4u, 0x2u, 0x1u, 0x3u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE608, "fe", 0u,
    },
    {
        copy::raw::rdata_008AE5EC,
        {
            0x2u, 0x0u, 0x4u, 0x2u, 0x1u, 0x3u, 0x1u, 0x4u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE5DC, "fe_mask", 0u,
    },
    {
        copy::raw::rdata_008AE5BC,
        {
            0x2u, 0x0u, 0x4u, 0x2u, 0x1u, 0x3u, 0x1u, 0x4u, 0x1u, 0x5u,
            0x1u, 0x6u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE5AC, "filter", 1u,
    },
    {
        copy::raw::rdata_008AE588,
        {
            0x2u, 0x0u, 0x4u, 0x2u, 0x1u, 0x3u, 0x1u, 0x4u, 0x1u, 0x5u,
            0x1u, 0x6u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE574, "overbright", 0u,
    },
    {
        copy::raw::rdata_008AE54C,
        {
            0x2u, 0x0u, 0x4u, 0x2u, 0x1u, 0x3u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE538, "screenfilter", 0u,
    },
    {
        copy::raw::rdata_008AE514,
        {
            0x2u, 0x0u, 0x4u, 0x2u, 0x1u, 0x3u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE500, "rain_drop", 0u,
    },
    {
        copy::raw::rdata_008AE4D8,
        {
            0x2u, 0x0u, 0x4u, 0x2u, 0x1u, 0x3u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE4C4, "runwaylight", 0u,
    },
    {
        copy::raw::rdata_008AE498,
        {
            0x3u, 0x0u, 0x1u, 0x3u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE480, "visualtreatment", 0u,
    },
    {
        copy::raw::rdata_008AE454,
        {
            0x2u, 0x0u, 0x4u, 0x2u, 0x1u, 0x3u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE440, "worldprelit", 0u,
    },
    {
        copy::raw::rdata_008AE41C,
        {
            0x2u, 0x0u, 0x4u, 0x2u, 0x1u, 0x3u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE408, "particles", 0u,
    },
    {
        copy::raw::rdata_008AE3E8,
        {
            0x2u, 0x0u, 0x2u, 0x1u, 0x4u, 0x2u, 0x1u, 0x3u, 0x1u, 0x4u,
            0x8u, 0xau,
        },
        copy::raw::rdata_008AE3D8, "skybox", 0u,
    },
    {
        copy::raw::rdata_008AE3B8,
        {
            0x2u, 0x0u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE3A0, "shadow_map_mesh", 0u,
    },
    {
        copy::raw::rdata_008AE374,
        {
            0x2u, 0x0u, 0x2u, 0x1u, 0x4u, 0x2u, 0x1u, 0x3u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE360, "skybox_cg", 0u,
    },
    {
        copy::raw::rdata_008AE334,
        {
            0x2u, 0x0u, 0x2u, 0x1u, 0x4u, 0x2u, 0x1u, 0x3u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE320, "shadow_cg", 0u,
    },
    {
        copy::raw::rdata_008AE2F8,
        {
            0x2u, 0x0u, 0x2u, 0x1u, 0x4u, 0x2u, 0x1u, 0x3u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE2E0, "car_shadow_map", 0u,
    },
    {
        copy::raw::rdata_008AE2B4,
        {
            0x2u, 0x0u, 0x2u, 0x1u, 0x4u, 0x2u, 0x1u, 0x3u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE2A0, "worlddepth", 0u,
    },
    {
        copy::raw::rdata_008AE278,
        {
            0x2u, 0x0u, 0x2u, 0x1u, 0x4u, 0x2u, 0x1u, 0x3u, 0x1u, 0x4u,
            0x3u, 0x9u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE25C, "worldnormalmapdepth", 0u,
    },
    {
        copy::raw::rdata_008AE230,
        {
            0x2u, 0x0u, 0x2u, 0x1u, 0x4u, 0x2u, 0x1u, 0x3u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE220, "cardepth", 1u,
    },
    {
        copy::raw::rdata_008AE1FC,
        {
            0x2u, 0x0u, 0x2u, 0x1u, 0x4u, 0x2u, 0x1u, 0x3u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE1E0, "glossywindowdepth", 0u,
    },
    {
        copy::raw::rdata_008AE1B4,
        {
            0x2u, 0x0u, 0x2u, 0x1u, 0x4u, 0x2u, 0x1u, 0x3u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE1A0, "treedepth", 0u,
    },
    {
        copy::raw::rdata_008AE174,
        {
            0x2u, 0x0u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE154, "shadow_map_mesh_depth", 0u,
    },
    {
        copy::raw::rdata_008AE124,
        {
            0x2u, 0x0u, 0x2u, 0x1u, 0x4u, 0x2u, 0x1u, 0x3u, 0x1u, 0x4u,
            0x3u, 0x9u, 0x8u, 0xau,
        },
        copy::raw::rdata_008AE108, "worldnormalmapnofog", 0u,
    },
};

std::uintptr_t FormatAddress(unsigned format) {
    const auto base = reinterpret_cast<std::uintptr_t>(shaderFormats);
    return base + format * sizeof(ShaderFormat);
}

const volatile ShaderFormat& ReadFormat(unsigned format) {
    return *reinterpret_cast<const volatile ShaderFormat*>(FormatAddress(format));
}
}  // namespace

int ShaderCatalog::Find(const ShaderNameHash& hash) {
    for (unsigned format = 0; format < kFormatCount; ++format) {
        const char* const name = static_cast<const char*>(ReadFormat(format).name);
        const unsigned long long candidate = ::nfs::hash::Hash64String(name);
        // The original also performs the 32-bit hash, even though it is unused.
        ::nfs::HashString(name);
        const unsigned low = hash.low;
        const unsigned high = hash.high;
        if (static_cast<unsigned>(candidate) == low &&
            static_cast<unsigned>(candidate >> 32) == high) {
            return static_cast<int>(format);
        }
    }
    return -1;
}

const unsigned* ShaderCatalog::DeclarationWords(unsigned format) {
    return ::nfs::OpaqueAt<const unsigned>(FormatAddress(format) +
        offsetof(ShaderFormat, declarationWords));
}

const char* ShaderCatalog::MaterialName(unsigned format) {
    return ReadFormat(format).materialName;
}

int FindShaderByHash_6c5760(const unsigned* key) {
    return ShaderCatalog::Find(*reinterpret_cast<const ShaderNameHash*>(key));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006c5760, nfs::render::FindShaderByHash_6c5760);
NFS_DIAGNOSTIC_CODE(0x006c5760, nfs::render::FindShaderByHash_6c5760);
