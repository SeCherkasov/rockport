#pragma once

#include <array>
#include <filesystem>
#include <string>
#include <vector>
#include <utility>
#include <span>
#include <cstdint>

namespace nfs::frontend::native { class NativeCarPartResolver; }
namespace nfs::render { struct TextureAsset; class TextureArchive; }
namespace nfs::car {
struct NativeVehicleSkin;
struct NativeVehicleLightTexture {
    unsigned source=0,off=0,on=0,mask=0;
};
struct NativeVehicleWindowTexture {
    unsigned source, clear, damaged, zone;
};
bool BuildVehicleTextureBindings(const frontend::native::NativeCarPartResolver&,
    const std::string& model,std::span<const std::int16_t> parts,
    std::vector<NativeVehicleLightTexture>&,std::vector<NativeVehicleWindowTexture>*,std::string& error);
void SelectVehicleWindowTextureAliases(std::span<const NativeVehicleWindowTexture>,unsigned zones,
    std::vector<std::pair<unsigned,unsigned>>&);
bool BuildVehicleLightTextureBindings(const frontend::native::NativeCarPartResolver&,
    const std::string& model,std::span<const std::int16_t> parts,
    std::vector<NativeVehicleLightTexture>&,std::string& error);
void SelectVehicleLightTextureAliases(std::span<const NativeVehicleLightTexture>,
    unsigned wanted,unsigned held,std::vector<std::pair<unsigned,unsigned>>&);
// CarRenderInfo's aliases reference selected part textures, not TPK records.
bool BuildVehicleLightTextureAliases(const frontend::native::NativeCarPartResolver&,
    const std::string& model,std::span<const std::int16_t> parts,
    std::vector<std::pair<unsigned,unsigned>>&,std::string& error);

// Compose the same selected parts in the garage and the driving world.
bool ResolveVehicleSkinTarget(const frontend::native::NativeCarPartResolver& resolver,
    const std::string& model,int vinyl,const render::TextureArchive& vehicle,
    const render::TextureArchive* shared,const render::TextureAsset*& target,std::string& error);
// The returned skin borrows pixels until the caller uploads the image.
bool ComposeVehicleSkin(const frontend::native::NativeCarPartResolver& resolver,
                        int paint, int vinyl, const std::array<int,4>& swatches,
                        const std::filesystem::path& vinylArchive, const std::string& model,
                        const render::TextureAsset* target, NativeVehicleSkin& skin,
                        std::vector<unsigned>& pixels, std::string& error);
}
