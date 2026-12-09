#include "game/render/shaders/shader_parameters.h"
#include "game/render/shaders/shader_types.h"
#include "game/memory/runtime_memory.h"
#include "game/string/string.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include <cstddef>

namespace nfs::render {
namespace {
template<class T> volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}
void* Parameters(ShaderBase& shader) {
    return At<void*>(&shader, offsetof(ShaderBase, params));
}

// Storage order is part of the material/shader contract. Keep the original names.
const unsigned kParamNames[kShaderParamCount] = {
    NFS_AT(rdata_008AF1F0),  // "AMBIENT"
    NFS_AT(rdata_008AF1E0),  // "AMBIENTCOEFF"
    NFS_AT(rdata_008AF1D0),  // "AMBIENTCOLOUR"
    NFS_AT(rdata_008AF1C4),  // "BLENDSTATE"
    NFS_AT(rdata_008AF1AC),  // "BASEMAGTEXTUREFILTER"
    NFS_AT(rdata_008AF194),  // "BASEMINTEXTUREFILTER"
    NFS_AT(rdata_008AF17C),  // "BASEMIPTEXTUREFILTER"
    NFS_AT(rdata_008AF164),  // "BASETEXTUREFILTERPARAM"
    NFS_AT(rdata_008AF154),  // "BLENDMATRICES"
    NFS_AT(rdata_008AF144),  // "COLORWRITEMODE"
    NFS_AT(rdata_008AF138),  // "CLOUDSCROLL"
    NFS_AT(rdata_008AF12C),  // "CULL_MODE"
    NFS_AT(rdata_008AF11C),  // "DIFFUSECOLOUR"
    NFS_AT(rdata_008AF110),  // "DiffuseMap"
    NFS_AT(rdata_008AF104),  // "DIFFUSEMIN"
    NFS_AT(rdata_008AF0F4),  // "DIFFUSERANGE"
    NFS_AT(rdata_008AF0E8),  // "DIFFUSETEX"
    NFS_AT(rdata_008AF0DC),  // "DISPLACEMAP"
    NFS_AT(rdata_008AF0D0),  // "DOFFALLOFF"
    NFS_AT(rdata_008AF0C4),  // "DOFOFFSET1"
    NFS_AT(rdata_008AF0B8),  // "DOFOFFSET2"
    NFS_AT(rdata_008AF0AC),  // "ENVMAPANGE"
    NFS_AT(rdata_008AF0A0),  // "ENVMAPMIN"
    NFS_AT(rdata_008AF094),  // "ENVMAPPOWER"
    NFS_AT(rdata_008AF084),  // "EnvMapTexture"
    NFS_AT(rdata_008AF074),  // "FFAMBIENTCOLOR"
    NFS_AT(rdata_008AF060),  // "FFSKYBLENDFACTOR"
    NFS_AT(rdata_008AF054),  // "FFSKYCOLOR"
    NFS_AT(rdata_008AF040),  // "FECOLORWRITEFLAG"
    NFS_AT(rdata_008AF034),  // "FEMaskMap"
    NFS_AT(rdata_008AF028),  // "FILTERBLEND"
    NFS_AT(rdata_008AF018),  // "FILTERTEXTURE0"
    NFS_AT(rdata_008AF008),  // "FILTERTEXTURE1"
    NFS_AT(rdata_008AEFF8),  // "FILTERTEXTURE2"
    NFS_AT(rdata_008AEFE8),  // "FILTERTEXTURE3"
    NFS_AT(rdata_008AEFD8),  // "FILTERWEIGHTS"
    NFS_AT(rdata_008AEFCC),  // "FOCALRANGE"
    NFS_AT(rdata_008AEFC0),  // "FOGCOLOR"
    NFS_AT(rdata_008AEFB8),  // "FOGON"
    NFS_AT(rdata_008AEFA8),  // "FOG_BR_PLUS_BM"
    NFS_AT(rdata_008AEF94),  // "FOG_ONE_OVER_BRBM"
    NFS_AT(rdata_008AEF88),  // "FOG_CONST_1"
    NFS_AT(rdata_008AEF7C),  // "FOG_CONST_2"
    NFS_AT(rdata_008AEF70),  // "FOG_CONST_3"
    NFS_AT(rdata_008AEF64),  // "FOGVALUE"
    NFS_AT(rdata_008AEF5C),  // "GAINMAP"
    NFS_AT(rdata_008AEF50),  // "HARMONIC"
    NFS_AT(rdata_008AEF3C),  // "HEADLIGHTCLIPMAT"
    NFS_AT(rdata_008AEF28),  // "HEADLIGHTCLIPTEX"
    NFS_AT(rdata_008AEF18),  // "HEADLIGHTCOLOR"
    NFS_AT(rdata_008AEF08),  // "HEADLIGHTTEX"
    NFS_AT(rdata_008AEEF8),  // "HEADLIGHTWVP"
    NFS_AT(rdata_008AEEE4),  // "HeightMapTexture"
    NFS_AT(rdata_008AEED0),  // "INVSHADOWSTRENGTH"
    NFS_AT(rdata_008AEEC4),  // "LIGHTCOLOR"
    NFS_AT(rdata_008AEEB8),  // "LIGHTDIR"
    NFS_AT(rdata_008AEEAC),  // "LOCALEYEPOS"
    NFS_AT(rdata_008AEE98),  // "LOCALLIGHTDIRVEC"
    NFS_AT(rdata_008AEE84),  // "LOCALCOLOURMATRIX"
    NFS_AT(rdata_008AEE6C),  // "LOCALDIRECTIONMATRIX"
    NFS_AT(rdata_008AEE60),  // "MOTIONALPHA"
    NFS_AT(rdata_008AEE4C),  // "NormalMapTexture"
    NFS_AT(rdata_008AEE38),  // "OPACITYMAPTEXTURE"
    NFS_AT(rdata_008AEE24),  // "OVERBRIGHTGREYSCALE"
    NFS_AT(rdata_008AEE10),  // "OVERBRIGHTOFFSET"
    NFS_AT(rdata_008AEDF8),  // "RAINDROPOFFSET"
    NFS_AT(rdata_008AEDE8),  // "RAINDROPALPHA"
    NFS_AT(rdata_008AEE08),  // "RAMPMAP"
    NFS_AT(rdata_008AEDD8),  // "REFLECTEDPROJ"
    NFS_AT(rdata_008AEDC8),  // "REFLECTEDTEX"
    NFS_AT(rdata_008AEDB8),  // "REFLECTEDTEXMIN"
    NFS_AT(rdata_008AEDA8),  // "SATURATIONSCALE"
    NFS_AT(rdata_008AED98),  // "SCREENOFFSET"
    NFS_AT(rdata_008AED88),  // "SHADOWCOLORMAP"
    NFS_AT(rdata_008AED70),  // "SHADOWCURRENTGEN_COLOR"
    NFS_AT(rdata_008AED64),  // "SHADOWLEVEL"
    NFS_AT(rdata_008AED58),  // "SHADOWMAP"
    NFS_AT(rdata_008AED48),  // "SHADOWMAPSCALE"
    NFS_AT(rdata_008AED38),  // "SHADOWTRANSFORM"
    NFS_AT(rdata_008AED28),  // "SPECULARCOLOUR"
    NFS_AT(rdata_008AED14),  // "SPECULARMAPTEXTURE"
    NFS_AT(rdata_008AED08),  // "SPECULARMIN"
    NFS_AT(rdata_008AECF8),  // "SPECULARPOWER"
    NFS_AT(rdata_008AECE8),  // "SPECULARRANGE"
    NFS_AT(rdata_008AECE0),  // "SPLINE"
    NFS_AT(rdata_008AECD0),  // "SKYMORPHALPHA"
    NFS_AT(rdata_008AECC0),  // "SKYMORPHALPHA2"
    NFS_AT(rdata_008AECB0),  // "SKYMORPHTEXTURE"
    NFS_AT(rdata_008AECA8),  // "SKYRGBA"
    NFS_AT(rdata_008AEC94),  // "SKY_TEXTURE_MISC_1"
    NFS_AT(rdata_008AEC80),  // "SKY_TEXTURE_MISC_2"
    NFS_AT(rdata_008AEC6C),  // "SKY_TEXTURE_MISC_3"
    NFS_AT(rdata_008AEC58),  // "SKY_DIFFUSESCALE"
    NFS_AT(rdata_008AEC4C),  // "SUNCOLOR"
    NFS_AT(rdata_008AEC3C),  // "TEXTUREOFFSET"
    NFS_AT(rdata_008AEC28),  // "TEXTUREOFFSETMATRIX"
    NFS_AT(rdata_008AEC1C),  // "TINTCOLOR"
    NFS_AT(rdata_008AEC10),  // "LOCALWORLD"
    NFS_AT(rdata_008AEBFC),  // "WINDOWREFLECTION"
    NFS_AT(rdata_008AEBE8),  // "WORLDLIGHTDIRVEC"
    NFS_AT(rdata_008AEBDC),  // "WORLDVIEW"
    NFS_AT(rdata_008AEBC8),  // "WORLDVIEWPROJECTION"
};

}  // namespace

void ShaderParameters::InitializeEntry(ShaderBase& shader, unsigned index) {
    const char* const name = reinterpret_cast<const char*>(kParamNames[index]);
    const unsigned offset = index * sizeof(ShaderParam);
    str::Copy(static_cast<char*>(Parameters(shader)) + offset, name);
    const unsigned hash = str::Hash(name);
    At<unsigned>(Parameters(shader), offset + offsetof(ShaderParam, hash)) = hash;
    At<unsigned>(Parameters(shader), offset + offsetof(ShaderParam, handle)) = 0;
}

void ShaderParameters::Initialize(ShaderBase& shader) {
    At<const void*>(&shader, offsetof(ShaderBase, vptr)) =
        reinterpret_cast<const void*>(NFS_AT(rdata_008AF1F8));
    At<unsigned char>(&shader, offsetof(ShaderBase, usesShaderProgram)) = 0;
    At<void*>(&shader, offsetof(ShaderBase, params)) =
        memory::runtime::Allocate(kShaderParamCount * sizeof(ShaderParam));
    for (unsigned level = 0; level != 4; ++level) {
        At<unsigned>(&shader, offsetof(ShaderBase, techniqueIndices) + level * 4) = 0xffffffffu;
        At<unsigned>(&shader, offsetof(ShaderBase, shaderLevels) + level * 4) = 0xffffffffu;
    }
    At<unsigned>(&shader, offsetof(ShaderBase, maximumDetailLevel)) = 0;
    for (unsigned index = 0; index != 65; ++index) {
        InitializeEntry(shader, index);
    }
    // Native 0x006C4950 initializes RAMPMAP before the two rain parameters.
    InitializeEntry(shader, 67);
    InitializeEntry(shader, 65);
    InitializeEntry(shader, 66);
    for (unsigned index = 68; index != kShaderParamCount; ++index) {
        InitializeEntry(shader, index);
    }
    At<void*>(&shader, offsetof(ShaderBase, material)) = nullptr;
}

ShaderBase* NFS_THISCALL ShaderBase_Ctor(ShaderBase* self) {
    ShaderParameters::Initialize(*self);
    return self;
}

ShaderBase* NFS_THISCALL Shader00_Ctor(ShaderBase* self) {
    ShaderParameters::Initialize(*self);
    At<const void*>(self, offsetof(ShaderBase, vptr)) = reinterpret_cast<const void*>(NFS_AT_INT(rdata_008AF1F8, 0xc));
    return self;
}
ShaderBase* NFS_THISCALL Shader01_Ctor(ShaderBase* self) {
    ShaderParameters::Initialize(*self);
    At<const void*>(self, offsetof(ShaderBase, vptr)) = reinterpret_cast<const void*>(NFS_AT_INT(rdata_008AF1F8, 0x18));
    return self;
}
ShaderBase* NFS_THISCALL Shader02_Ctor(ShaderBase* self) {
    ShaderParameters::Initialize(*self);
    At<const void*>(self, offsetof(ShaderBase, vptr)) = reinterpret_cast<const void*>(NFS_AT_INT(rdata_008AF1F8, 0x24));
    return self;
}
ShaderBase* NFS_THISCALL Shader03_Ctor(ShaderBase* self) {
    ShaderParameters::Initialize(*self);
    At<const void*>(self, offsetof(ShaderBase, vptr)) = reinterpret_cast<const void*>(NFS_AT_INT(rdata_008AF1F8, 0x30));
    return self;
}
ShaderBase* NFS_THISCALL Shader04_Ctor(ShaderBase* self) {
    ShaderParameters::Initialize(*self);
    At<const void*>(self, offsetof(ShaderBase, vptr)) = reinterpret_cast<const void*>(NFS_AT_INT(rdata_008AF1F8, 0x3c));
    return self;
}
ShaderBase* NFS_THISCALL Shader05_Ctor(ShaderBase* self) {
    ShaderParameters::Initialize(*self);
    At<const void*>(self, offsetof(ShaderBase, vptr)) = reinterpret_cast<const void*>(NFS_AT_INT(rdata_008AF1F8, 0x48));
    return self;
}
ShaderBase* NFS_THISCALL Shader06_Ctor(ShaderBase* self) {
    ShaderParameters::Initialize(*self);
    At<const void*>(self, offsetof(ShaderBase, vptr)) = reinterpret_cast<const void*>(NFS_AT_INT(rdata_008AF1F8, 0x54));
    return self;
}
ShaderBase* NFS_THISCALL Shader07_Ctor(ShaderBase* self) {
    ShaderParameters::Initialize(*self);
    At<const void*>(self, offsetof(ShaderBase, vptr)) = reinterpret_cast<const void*>(NFS_AT_INT(rdata_008AF1F8, 0x60));
    return self;
}
ShaderBase* NFS_THISCALL Shader08_Ctor(ShaderBase* self) {
    ShaderParameters::Initialize(*self);
    At<const void*>(self, offsetof(ShaderBase, vptr)) = reinterpret_cast<const void*>(NFS_AT_INT(rdata_008AF1F8, 0x6c));
    return self;
}
ShaderBase* NFS_THISCALL Shader09_Ctor(ShaderBase* self) {
    ShaderParameters::Initialize(*self);
    At<const void*>(self, offsetof(ShaderBase, vptr)) = reinterpret_cast<const void*>(NFS_AT_INT(rdata_008AF1F8, 0x78));
    return self;
}
ShaderBase* NFS_THISCALL Shader10_Ctor(ShaderBase* self) {
    ShaderParameters::Initialize(*self);
    At<const void*>(self, offsetof(ShaderBase, vptr)) = reinterpret_cast<const void*>(NFS_AT_INT(rdata_008AF1F8, 0x84));
    return self;
}
ShaderBase* NFS_THISCALL Shader11_Ctor(ShaderBase* self) {
    ShaderParameters::Initialize(*self);
    At<const void*>(self, offsetof(ShaderBase, vptr)) = reinterpret_cast<const void*>(NFS_AT_INT(rdata_008AF1F8, 0x90));
    return self;
}
ShaderBase* NFS_THISCALL Shader12_Ctor(ShaderBase* self) {
    ShaderParameters::Initialize(*self);
    At<const void*>(self, offsetof(ShaderBase, vptr)) = reinterpret_cast<const void*>(NFS_AT_INT(rdata_008AF1F8, 0x9c));
    return self;
}
ShaderBase* NFS_THISCALL Shader13_Ctor(ShaderBase* self) {
    ShaderParameters::Initialize(*self);
    At<const void*>(self, offsetof(ShaderBase, vptr)) = reinterpret_cast<const void*>(NFS_AT_INT(rdata_008AF1F8, 0xa8));
    return self;
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006c3d20, nfs::render::ShaderBase_Ctor);
NFS_DIAGNOSTIC_CODE(0x006c3d20, nfs::render::ShaderBase_Ctor);

NFS_BIND_CODE(0x006c5110, nfs::render::Shader00_Ctor);
NFS_DIAGNOSTIC_CODE(0x006c5110, nfs::render::Shader00_Ctor);
NFS_BIND_CODE(0x006c5130, nfs::render::Shader01_Ctor);
NFS_DIAGNOSTIC_CODE(0x006c5130, nfs::render::Shader01_Ctor);
NFS_BIND_CODE(0x006c5170, nfs::render::Shader02_Ctor);
NFS_DIAGNOSTIC_CODE(0x006c5170, nfs::render::Shader02_Ctor);
NFS_BIND_CODE(0x006c51a0, nfs::render::Shader03_Ctor);
NFS_DIAGNOSTIC_CODE(0x006c51a0, nfs::render::Shader03_Ctor);
NFS_BIND_CODE(0x006c51c0, nfs::render::Shader04_Ctor);
NFS_DIAGNOSTIC_CODE(0x006c51c0, nfs::render::Shader04_Ctor);
NFS_BIND_CODE(0x006c51e0, nfs::render::Shader05_Ctor);
NFS_DIAGNOSTIC_CODE(0x006c51e0, nfs::render::Shader05_Ctor);
NFS_BIND_CODE(0x006c5200, nfs::render::Shader06_Ctor);
NFS_DIAGNOSTIC_CODE(0x006c5200, nfs::render::Shader06_Ctor);
NFS_BIND_CODE(0x006c5220, nfs::render::Shader07_Ctor);
NFS_DIAGNOSTIC_CODE(0x006c5220, nfs::render::Shader07_Ctor);
NFS_BIND_CODE(0x006c5250, nfs::render::Shader08_Ctor);
NFS_DIAGNOSTIC_CODE(0x006c5250, nfs::render::Shader08_Ctor);
NFS_BIND_CODE(0x006c5270, nfs::render::Shader09_Ctor);
NFS_DIAGNOSTIC_CODE(0x006c5270, nfs::render::Shader09_Ctor);
NFS_BIND_CODE(0x006c5290, nfs::render::Shader10_Ctor);
NFS_DIAGNOSTIC_CODE(0x006c5290, nfs::render::Shader10_Ctor);
NFS_BIND_CODE(0x006c52d0, nfs::render::Shader11_Ctor);
NFS_DIAGNOSTIC_CODE(0x006c52d0, nfs::render::Shader11_Ctor);
NFS_BIND_CODE(0x006c5300, nfs::render::Shader12_Ctor);
NFS_DIAGNOSTIC_CODE(0x006c5300, nfs::render::Shader12_Ctor);
NFS_BIND_CODE(0x006c5330, nfs::render::Shader13_Ctor);
NFS_DIAGNOSTIC_CODE(0x006c5330, nfs::render::Shader13_Ctor);
