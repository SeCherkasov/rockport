#pragma once
#include "game/render/resources/solid_archive.h"
#include "game/render/resources/texture_archive.h"
#include "game/render/scene/xbox360_geometry_overlay.h"
#include "game/render/textures/xbox360_texture_metadata.h"
#include "core/config.h"
#include <array>
namespace nfs::render {
struct NativeProfileGeometry {
    unsigned shader=0;
    std::array<unsigned,5> textureKeys{};
    bool shaderChanged=false;
};
inline bool SelectNativeProfileTextureKeys(const SolidModel& solid,GraphicsProfile profile,
        std::vector<unsigned>& keys,std::string& error) {
    keys=solid.textureKeys;
    if(profile!=GraphicsProfile::Xbox360)return true;
    if(xbox360::GeometryOverlayReadiness()!=0){error="Xbox geometry delta is not prepared";return false;}
    for(unsigned slot=0;slot<keys.size();++slot){
        bool changed=false;
        if(!xbox360::GeometryTextureKey(solid.key,slot,solid.textureKeys[slot],keys[slot],changed)){
            error="Xbox geometry texture-table baseline mismatch: "+solid.name;return false;
        }
    }
    return true;
}
// SelectProfileGeometry's baseline guards; only private draw bindings change.
inline bool SelectNativeProfileGeometry(const SolidModel& solid,unsigned element,
        GraphicsProfile profile,NativeProfileGeometry& output,std::string& error) {
    if(element>=solid.meshes.size()){error="invalid native geometry element";return false;}
    const auto& mesh=solid.meshes[element];output={};output.shader=mesh.shaderIndex;
    if(profile==GraphicsProfile::Xbox360 && xbox360::GeometryOverlayReadiness()!=0){error="Xbox geometry delta is not prepared";return false;}
    if(profile==GraphicsProfile::Xbox360 && !xbox360::GeometryShaderOverride(solid.key,element,
            mesh.shaderIndex,output.shader,output.shaderChanged)){
        error="Xbox geometry shader baseline mismatch: "+solid.name;return false;
    }
    for(unsigned n=0;n<output.textureKeys.size();++n){
        const unsigned slot=mesh.textureSlots[n];
        if(slot>=solid.textureKeys.size())continue;
        output.textureKeys[n]=solid.textureKeys[slot];
        bool changed=false;
        if(profile==GraphicsProfile::Xbox360 && !xbox360::GeometryTextureKey(solid.key,slot,
                solid.textureKeys[slot],output.textureKeys[n],changed)){
            error="Xbox geometry texture baseline mismatch: "+solid.name;return false;
        }
    }
    return true;
}
// Adapt only the owned metadata fields to the original pure producer. The
// archive's pixels/records are never copied or changed for a profile switch.
inline TextureAsset NativeProfileTextureSurface(const TextureAsset& texture,
        unsigned requestedKey,unsigned authoredEffect,bool diffuse) {
    std::array<unsigned char,0x7c> original{};
    original[0x4f]=texture.addressMode;original[0x51]=texture.sortPriority;
    original[0x54]=texture.sortMode;original[0x55]=texture.alphaTest;original[0x56]=texture.blendType;
    original[0x57]=texture.surfaceFlags;
    XboxTextureRecordCopy copied{};
    BuildXboxTextureMetadata({requestedKey,authoredEffect,diffuse,true,false},original.data(),copied);
    TextureAsset surface;
    surface.key=requestedKey;surface.effectKey=authoredEffect;
    surface.addressMode=copied.bytes[0x4f];surface.sortPriority=copied.bytes[0x51];
    surface.sortMode=copied.bytes[0x54];surface.alphaTest=copied.bytes[0x55];surface.blendType=copied.bytes[0x56];
    surface.surfaceFlags=copied.bytes[0x57];
    // The profile metadata producer changes sampler/alpha/order fields only.
    surface.uvAnimation=texture.uvAnimation;
    return surface;
}
}
