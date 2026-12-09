#pragma once

#include "game/render/lighting/light_context.h"
#include "game/render/resources/solid_archive.h"
#include <array>
#include <filesystem>
#include <span>
#include <utility>

namespace nfs::render {class NativeRaceEnvironment;class TextureArchive;}
namespace nfs::car {
using NativeVehicleMatrix = std::array<float,16>;
// Geometry and texture owners must outlive the GPU renderer. Each entry is one
// selected solid instance; repeated tire solids can use separate wheel frames.
struct NativeVehicleDraw {
    const render::SolidModel* model = nullptr;
    NativeVehicleMatrix world{};
    // Rebuild755800 gives the six authored decal holders independent tables.
    std::span<const std::pair<unsigned,unsigned>> textureAliases{};
    bool castsShadow = true;
};
struct NativeVehicleLighting {
    render::LightRig rig{};
    const float* sunDirection = nullptr;
    void* environment = nullptr; // Borrowed race reflection cube, when available.
    const render::NativeRaceEnvironment* sky = nullptr;
    const render::TextureArchive* sharedTextures = nullptr;
    void* shadowMap=nullptr;
    void* shadowColourMap=nullptr;
    const NativeVehicleMatrix* shadowProjection=nullptr;
    unsigned shadowWidth=0,shadowHeight=0;
};
struct NativeVehicleSkin {
    unsigned key=0,width=0,height=0;
    std::span<const unsigned> pixels;
};
}
