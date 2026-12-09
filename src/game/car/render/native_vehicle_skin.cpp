#include "game/car/render/native_vehicle_skin.h"
#include "game/car/parts/native_car_part_resolver.h"
#include "game/car/render/native_vehicle_draw.h"
#include "game/car/render/skin_layer_colours.h"
#include "game/render/resources/texture_archive.h"
#include "platform/game_directory.h"

#include <cstring>
#include <limits>
#include <fstream>
#include <sstream>

namespace nfs::car {
namespace {
unsigned TextureKey(std::string_view name) {
    unsigned hash=0xffffffffu;
    for(unsigned char c:name)hash=hash*33u+c;
    return hash;
}
}
bool BuildVehicleTextureBindings(const frontend::native::NativeCarPartResolver& resolver,
        const std::string& model,std::span<const std::int16_t> parts,
        std::vector<NativeVehicleLightTexture>& aliases,std::vector<NativeVehicleWindowTexture>* windows,std::string& error) {
    std::ifstream file(platform::BundledAssetPath("manifests/garage-scene.txt"));
    if(!file){error="cannot open vehicle texture alias bindings";return false;}
    aliases.clear();
    if(windows)windows->clear();
    std::string line;
    while(std::getline(file,line)) {
        std::istringstream row(line);std::string kind;row>>kind;
        if(windows&&kind=="vehicle-window-alias"){
            std::string source,clear,damaged;
            unsigned zone;
            if(!(row>>source>>clear>>zone>>damaged)||zone>=10){
                error="invalid vehicle window variant";return false;
            }
            windows->push_back({TextureKey(source),TextureKey(clear),TextureKey(damaged),zone});
            continue;
        }
        if(kind!="vehicle-light-alias"&&kind!="vehicle-brake-alias")continue;
        unsigned slot;std::string stem,source,suffix;
        if(!(row>>slot>>stem>>source>>suffix)||slot>=parts.size()) {
            error="invalid vehicle light texture alias";return false;
        }
        // RideInfo+48+slot*4; UsageBuilder reads headlight at +148.
        // CarPart74D0D0 resolves this exact optional texture seed attribute.
        unsigned seed=resolver.TaggedValue(parts[slot],0x10c98090u);
        if(!seed)seed=TextureKey(model+stem);
        const auto seeded=[&](std::string_view text){unsigned key=seed;for(unsigned char c:text)key=key*33u+c;return key;};
        NativeVehicleLightTexture alias{TextureKey(source),seeded(suffix),seeded(suffix),0};
        if(kind=="vehicle-brake-alias"){
            std::string on;
            if(!(row>>on>>alias.mask)||!(alias.mask&0x38u)||(alias.mask&~0x38u)){
                error="invalid vehicle brake texture binding";return false;
            }
            alias.on=seeded(on);
        }
        aliases.push_back(alias);
    }
    return true;
}
bool BuildVehicleLightTextureBindings(const frontend::native::NativeCarPartResolver& resolver,
        const std::string& model,std::span<const std::int16_t> parts,
        std::vector<NativeVehicleLightTexture>& lights,std::string& error) {
    return BuildVehicleTextureBindings(resolver,model,parts,lights,nullptr,error);
}
void SelectVehicleWindowTextureAliases(std::span<const NativeVehicleWindowTexture> windows,
        unsigned zones,std::vector<std::pair<unsigned,unsigned>>& aliases) {
    // UpdatePartVariants742680 changes the glass at level two.
    aliases.clear();aliases.reserve(windows.size());
    for(const auto& window:windows){
        const unsigned level=(zones>>(3*window.zone))&7u;
        aliases.emplace_back(window.source,level>=2?window.damaged:window.clear);
    }
}
void SelectVehicleLightTextureAliases(std::span<const NativeVehicleLightTexture> bindings,
        unsigned wanted,unsigned held,std::vector<std::pair<unsigned,unsigned>>& aliases) {
    aliases.clear();aliases.reserve(bindings.size());
    for(const auto& b:bindings)aliases.emplace_back(b.source,(!(held&b.mask)&&(wanted&b.mask))?b.on:b.off);
}
bool BuildVehicleLightTextureAliases(const frontend::native::NativeCarPartResolver& resolver,
        const std::string& model,std::span<const std::int16_t> parts,
        std::vector<std::pair<unsigned,unsigned>>& aliases,std::string& error) {
    std::vector<NativeVehicleLightTexture> bindings;
    if(!BuildVehicleLightTextureBindings(resolver,model,parts,bindings,error))return false;
    SelectVehicleLightTextureAliases(bindings,0,0,aliases);return true;
}
bool ResolveVehicleSkinTarget(const frontend::native::NativeCarPartResolver& resolver,
        const std::string& model,int vinyl,const render::TextureArchive& vehicle,
        const render::TextureArchive* shared,const render::TextureAsset*& target,std::string& error) {
    const auto find=[&](unsigned key){const auto* t=vehicle.Find(key);return t?t:shared?shared->Find(key):nullptr;};
    target=find(TextureKey(model+"_SKIN1"));
    // Authored vinyls retain ComposeVehicleSkin's existing image-size path.
    if(target||vinyl>=0||!resolver.UsesCompositeSkin(model))return true;
    // SetCompositeNameHash747F10 assigns the frontend dummy. Each native ride
    // owns its composite image, so this borrowed authored template stays intact.
    std::ifstream file(platform::BundledAssetPath("manifests/garage-scene.txt"));
    if(!file){error="cannot open vehicle skin template binding";return false;}
    std::string line;
    while(std::getline(file,line)) {
        std::istringstream row(line);std::string kind,name;row>>kind;
        if(kind!="vehicle-skin-template")continue;
        if(!(row>>name)||!(target=find(TextureKey(name)))){error="missing authored vehicle skin template";return false;}
        return true;
    }
    error="missing vehicle skin template binding";return false;
}
bool ComposeVehicleSkin(const frontend::native::NativeCarPartResolver& resolver,
                        int paint, int vinyl, const std::array<int,4>& swatches,
                        const std::filesystem::path& vinylArchive, const std::string& model,
                        const render::TextureAsset* target, NativeVehicleSkin& skin,
                        std::vector<unsigned>& pixels, std::string& error) {
    skin={};
    // SetCompositeNameHash747F10 keeps RideInfo+3C zero for these models.
    // Compose749520 then returns without repainting the authored skin.
    if(!resolver.UsesCompositeSkin(model))return true;
    // 749520 leaves the base skin alone without paint. PrepareLayer refuses
    // a present vinyl with no NUMCOLOURS, but a missing part permits repaint.
    if(paint<0 || (vinyl>=0 && !resolver.TaggedValue(vinyl,TextureKey("NUMCOLOURS"))))return true;
    render::TextureArchive vinyls;
    const render::TextureAsset* image=nullptr;
    const render::TextureAsset* mask=nullptr;
    const auto name=resolver.TaggedText(vinyl,0xfd35fe70u);
    if(!name.empty()){
        const auto stem=model+"_"+std::string(name);
        const std::array keys{TextureKey(stem),TextureKey(stem+"_MASK")};
        if(!vinyls.LoadMatching(vinylArchive,keys,error))return false;
        image=vinyls.Find(keys[0]);mask=vinyls.Find(keys[1]);
        if(!target)target=image;
    }
    if(!target)return true;
    const auto count=std::size_t(target->width)*target->height;
    if(!count || count>std::numeric_limits<unsigned>::max()/4){
        error="invalid vehicle skin extent";return false;
    }
    using platform::render::gpu::Format;
    const auto compatible=[&](const render::TextureAsset& texture){
        return texture.format==Format::BGRA8 && texture.width==target->width &&
               texture.height==target->height && texture.pixels.size()>=count*4;
    };
    const bool hasLayer=image && mask;
    if(hasLayer && (!compatible(*image) || !compatible(*mask))){
        error="unsupported selected vehicle vinyl image";return false;
    }
    const auto colour=[&](int part){
        return (resolver.TaggedValue(part,0x0000d99au)&255) |
               ((resolver.TaggedValue(part,0x02ddc8f0u)&255)<<8) |
               ((resolver.TaggedValue(part,0x00136707u)&255)<<16) |
               ((resolver.TaggedValue(part,0x02daab07u)&255)<<24);
    };
    pixels.assign(count,0);
    if(compatible(*target))std::memcpy(pixels.data(),target->pixels.data(),count*4);
    std::vector<unsigned> source;
    if(hasLayer){
        source.resize(count);
        std::memcpy(source.data(),image->pixels.data(),count*4);
    }
    SkinLayerPixels layer{hasLayer,resolver.TaggedValue(vinyl,0x039dd714u)!=0,
                          source.data(),hasLayer?mask->pixels.data():nullptr,{}};
    for(unsigned i=0;i<4;++i)layer.colours[i]=swatches[i]<0?0xffu<<(8*i):colour(swatches[i]);
    const auto ground=colour(paint);
    unsigned keys[]{ground,ground,ground,ground};
    SkinMarkerTable markers{};
    RepaintSkinPixels(pixels.data(),int(count),ground,keys,&layer,hasLayer?1:0,markers);
    skin={TextureKey(model+"_SKIN1"),target->width,target->height,pixels};
    return true;
}
}
