#pragma once
#include <array>
#include <filesystem>
#include <cstdint>
#include <string>
namespace nfs::render {class TextureArchive;}
namespace nfs::frontend::native {
struct NativePlayerCarRide;
class NativePlayerCarCatalog;
bool ReadNativeDefaultGaugeCar(const std::filesystem::path&,const NativePlayerCarCatalog&,
                               unsigned& recordKey,std::string& error);
struct NativeGaugeLayout {
    unsigned style=0,ceiling=0;
    std::array<unsigned,3> colours{};
    float redlinePosition=0,dragRedlinePosition=0;
};
// ResolveHudRpmLine57C000 reads the selected FE record independently of
// LocalPlayer's live tachometer interface (6F1508).
bool ReadNativeGaugeLayout(const std::filesystem::path&,const NativePlayerCarRide&,
                           const std::array<std::int16_t,4>* customization,NativeGaugeLayout&,std::string& error);
// HudResourceManager::BeginHudLoad binds the independent layout-2 line image.
bool PrepareNativeDragGaugeArt(const std::filesystem::path&,unsigned ceiling,
                              render::TextureArchive&,void* device,unsigned& texture,std::string& error);
struct NativeGaugeArt {unsigned lines=0,fill=0,needle=0;};
bool PrepareNativeGaugeArt(const std::filesystem::path& root,unsigned style,unsigned ceiling,
                          render::TextureArchive&,void* device,NativeGaugeArt&,std::string& error,
                          bool includeInduction=false);
}
