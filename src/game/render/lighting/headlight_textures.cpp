#include "platform/render/materials.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/render/lighting/headlight_textures.h"
#include "game/render/shaders/shader_types.h"
#include "game/math/scalar/integer_conversion.h"
#include "platform/render.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::str { unsigned Hash(const char* text); }
namespace nfs::render { void* GetTextureInfo_503400(unsigned key, int warn, int unloaded); }

namespace nfs::render {
namespace {
template<class T> const volatile T& At(const void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<const volatile Aliased*>(static_cast<const unsigned char*>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
long double Wide(float value) { return value; }

struct LockedRamp {
    int pitch;
    unsigned* volatile pixels;
};
static_assert(sizeof(LockedRamp) == 8);

enum class Parameter : unsigned { ClipTexture = 48, HeadlightTexture = 50 };
void* ParameterHandle(void* current, Parameter parameter) {
    void* const parameters = At<void*>(current, offsetof(ShaderBase, params));
    return At<void*>(parameters,
        static_cast<unsigned>(parameter) * sizeof(ShaderParam) + offsetof(ShaderParam, handle));
}

unsigned Channel(unsigned address) {
    return static_cast<unsigned>(math::IntegerConversion::ToInt32(
        Wide(Global<const float>(address)) * Global<const float>(NFS_AT(sharedUnsignedByteMaximum))));
}
}

void HeadlightTextures::Bind(const ShaderBase& shader) {
    const unsigned hash = str::Hash(reinterpret_cast<const char*>(NFS_AT(rdata_008AF2AC)));
    void* const info = GetTextureInfo_503400(hash, 1, 0);
    void* current = Global<void*>(NFS_AT(bss_00982C80));
    void* effect = At<void*>(current, offsetof(ShaderBase, material));
    void* const texture = At<void*>(At<void*>(info, 0), 0x18);
    platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(ParameterHandle(current, Parameter::HeadlightTexture)), texture);
    // Both resources are fetched again after the first effect callback.
    current = Global<void*>(NFS_AT(bss_00982C80));
    effect = At<void*>(current, offsetof(ShaderBase, material));
    void* const ramp = Global<void*>(NFS_AT(bss_0093D068));
    platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(ParameterHandle(current, Parameter::ClipTexture)), ramp);
    if (At<unsigned char>(&shader, offsetof(ShaderBase, usesShaderProgram)) != 0) {
        return;
    }
    void* const device = Global<void*>(NFS_AT(bss_00982BDC));
    unsigned factor = Channel(NFS_AT(data_008FAE88)) << 8;
    factor = (factor | Channel(NFS_AT(data_008FAE8C))) << 8;
    factor |= Channel(NFS_AT(data_008FAE8C, __builtin_offsetof(::nfs::copy::Data_008FAE8C, field_04)));
    ::nfs::platform::render::SetSurfaceTint(device, factor);
}

void HeadlightTextures::BuildRamp() {
    void* const device = Global<void*>(NFS_AT(bss_00982BDC));
    // A zero mip count requests the full chain, as at original 0x006C5387.
    platform::render::CreateImage(device, {{static_cast<unsigned>(0x40), static_cast<unsigned>(1)}, ::nfs::platform::render::gpu::Format::BGRA8, static_cast<unsigned>(0), 1, 1, false}, reinterpret_cast<void**>(NFS_AT(bss_0093D068)));
    void* texture = Global<void*>(NFS_AT(bss_0093D068));
    LockedRamp locked;
    platform::render::MapTexture(texture, 0, &locked, ::nfs::platform::render::MapAccess::Write);
    FillWords(locked.pixels, 0, 0x21);
    for (int texel = 0x21; texel < 0x30; ++texel) {
        const unsigned level = static_cast<unsigned>(math::IntegerConversion::ToInt32(
            SquareRoot(Wide(Global<const float>(NFS_AT(sharedUnitAndBaseInterface))) -
                       static_cast<long double>(texel - 0x21) *
                       Global<const float>(NFS_AT(sharedFloatOneFifteenth))) *
            Global<const float>(NFS_AT(sharedUnsignedByteMaximum))));
        unsigned word = level << 8 | level;
        word = word << 8 | level;
        word = word << 8 | level;
        locked.pixels[texel] = word;
    }
    FillWords(locked.pixels + 0x30, 0, 0x10);
    texture = Global<void*>(NFS_AT(bss_0093D068));
    platform::render::UnlockTexture(texture, 0);
}

void NFS_THISCALL BindHeadlights_6c57e0(void* self) {
    HeadlightTextures::Bind(*static_cast<const ShaderBase*>(self));
}
void BuildRampTexture_6c5370() { HeadlightTextures::BuildRamp(); }

}  // namespace nfs::render

NFS_BIND_CODE(0x006c5370, nfs::render::BuildRampTexture_6c5370);
NFS_DIAGNOSTIC_CODE(0x006c5370, nfs::render::BuildRampTexture_6c5370);
NFS_BIND_CODE(0x006c57e0, nfs::render::BindHeadlights_6c57e0);
NFS_DIAGNOSTIC_CODE(0x006c57e0, nfs::render::BindHeadlights_6c57e0);
