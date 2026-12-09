#pragma once
#include "game/car/render/native_vehicle_draw.h"
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace nfs::frontend::native {class NativeCarPartResolver;}
namespace nfs::render {class TextureArchive;}
namespace nfs::car {
// Rebuild755800 gives each authored decal solid its own eight substitutions.
using NativeVehicleDecalTable=std::array<std::pair<unsigned,unsigned>,8>;
using NativeVehicleDecals=std::array<NativeVehicleDecalTable,6>;
bool BuildVehicleDecalTextures(const frontend::native::NativeCarPartResolver&,
    std::span<const std::int16_t> parts,NativeVehicleDecals&,std::string& error);
std::vector<unsigned> VehicleDecalTextureKeys(const NativeVehicleDecals&);
bool LoadVehicleDecalTextures(const std::filesystem::path& root,
    const NativeVehicleDecals&,render::TextureArchive&,std::string& error);
}
