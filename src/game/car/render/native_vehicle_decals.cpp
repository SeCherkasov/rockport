#include "game/car/render/native_vehicle_decals.h"
#include "game/car/parts/native_car_part_resolver.h"
#include "game/render/resources/texture_archive.h"
#include <algorithm>

namespace nfs::car {
namespace {
unsigned Hash(std::string_view text,unsigned seed=0xffffffffu){for(unsigned char c:text)seed=seed*33u+c;return seed;}
}
bool BuildVehicleDecalTextures(const frontend::native::NativeCarPartResolver& resolver,
        std::span<const std::int16_t> parts,NativeVehicleDecals& output,std::string& error){
    if(parts.size()<131){error="decal replacement tables require the complete RideInfo parts";return false;}
    // CarRenderInfo::UpdateDecalTextures (74DA80) starts every region at
    // DEFAULTALPHA, then resolves NAME plus its holder's authored SHAPE.
    constexpr std::string_view names[]{"DUMMY_DECAL1","DUMMY_DECAL2","DUMMY_DECAL3","DUMMY_DECAL4",
        "DUMMY_DECAL5","DUMMY_DECAL6","DUMMY_NUMBER_LEFT","DUMMY_NUMBER_RIGHT"};
    const unsigned clear=Hash("DEFAULTALPHA");
    for(auto& region:output)for(unsigned i=0;i<8;++i)region[i]={Hash(names[i]),clear};
    if(parts[63]<0)return true;
    for(unsigned region=0;region<6;++region){
        const int holder=parts[70+region];
        if(holder<0||!resolver.HasTaggedValue(holder,Hash("SIZE")))continue;
        const unsigned shape=resolver.TaggedValue(holder,Hash("SHAPE"));
        if(!resolver.HasTaggedValue(holder,Hash("SHAPE")))continue;
        const std::string_view suffix=shape==Hash("SQUARE")?"_SQUARE":shape==Hash("RECT")?"_RECT":shape==Hash("WIDE")?"_WIDE":"";
        if(suffix.empty()){error="selected decal holder has an unsupported authored SHAPE";return false;}
        for(unsigned i=0;i<8;++i){
            const int part=parts[83+region*8+i];
            if(part<0)continue;
            output[region][i].second=Hash(suffix,resolver.TaggedValue(part,Hash("NAME")));
        }
    }
    return true;
}
std::vector<unsigned> VehicleDecalTextureKeys(const NativeVehicleDecals& bindings){
    std::vector<unsigned> result;
    for(const auto& region:bindings)for(const auto& [source,replacement]:region){
        static_cast<void>(source);
        // ModelRenderer::ResolveElementResources omits DEFAULTALPHA draws.
        if(replacement==Hash("DEFAULTALPHA"))continue;
        if(std::find(result.begin(),result.end(),replacement)==result.end())result.push_back(replacement);
    }
    return result;
}
bool LoadVehicleDecalTextures(const std::filesystem::path& root,const NativeVehicleDecals& bindings,
        render::TextureArchive& textures,std::string& error){
    const auto keys=VehicleDecalTextureKeys(bindings);
    if(keys.empty())return true;
    if(!textures.LoadMatching(root/"CARS/TEXTURES.BIN",keys,error))return false;
    for(unsigned key:keys)if(!textures.Find(key)){
        error="missing authored vehicle decal texture "+std::to_string(key);return false;
    }
    return true;
}
}
