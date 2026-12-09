#include "game/frontend/garage/native_gauge_art.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/render/resources/texture_archive.h"
#include <algorithm>
#include <span>
#include <cstdio>
#include <bit>
#include <cmath>
#include <cstring>
#include "game/frontend/garage/native_player_car_catalog.h"
#include "game/car/parts/native_car_part_resolver.h"
#include "game/attrib/images/native_driving_attributes.h"

namespace nfs::frontend::native {
bool ReadNativeDefaultGaugeCar(const std::filesystem::path& root,const NativePlayerCarCatalog& cars,
        unsigned& recordKey,std::string& error) {
    attrib::NativeAttributeImage frontend;
    if(!frontend.Load(root/"GLOBAL/FE_ATTRIB.bin","frontend",error))return false;
    const auto* defaults=frontend.Find(0x85885722u,0xeec2271au);
    if(!defaults||!frontend.Range(defaults->base,0x14)){error="missing frontend default gauge car";return false;}
    const unsigned physicsKey=frontend.Word(defaults->base+0x10);
    // FEPlayerCarDB::DefaultCarKey57FB50 returns the first matching record,
    // without the Quick Race availability/category filters.
    for(const auto& car:cars.Cars())if(car.physicsKey==physicsKey){recordKey=car.recordKey;return true;}
    error="frontend default gauge car is absent from the player garage";return false;
}
bool ReadNativeGaugeLayout(const std::filesystem::path& root,const NativePlayerCarRide& ride,
        const std::array<std::int16_t,4>* customization,NativeGaugeLayout& out,std::string& error) {
    attrib::NativeDrivingAttributes attributes;
    if(!attributes.Load(root,ride.physicsKey,error))return false;
    // SelectLinesCollection57C000 binds this FE record's stock engine; the
    // actual racing engine retains its own tuning and RPM limits.
    const auto& engine=attributes.Record(attrib::ReferenceKey::Engine).bytes;
    if(engine.size()<0x5c){error="missing frontend gauge engine layout";return false;}
    float maximum,redline;
    std::memcpy(&maximum,engine.data()+0x54,4);std::memcpy(&redline,engine.data()+0x58,4);
    if(!std::isfinite(maximum)||!std::isfinite(redline)||!(maximum>0)) {
        error="invalid frontend gauge RPM limits";return false;
    }
    out.ceiling=maximum<7000?7000:maximum<8000?8000:maximum<9000?9000:10000;
    // ResolveHudRpmLine57C000's shared thresholds and normal/drag mask angles.
    // These are code constants (8A0E14..9C), never car-specific limits.
    struct Rung {float threshold,position,dragPosition;};
    static constexpr Rung bands[4][4]{
        {{6500,164.5f,39.25f},{6000,149.5f,32.25f},{5500,131.5f,26},{0,113.5f,19.25f}},
        {{7500,165,40},{7000,152,34},{6500,138,28.25f},{6000,123,22.5f}},
        {{8500,166,42},{8000,154,37},{7500,140.5f,32.25f},{7000,127,27}},
        {{9500,167,41.5f},{9000,156,37},{8500,145,31.5f},{8000,134,27}}};
    static constexpr float fallback[]{113.5f,110,115,123};
    static constexpr float dragFallback[]{19.25f,17.25f,22,22.75f};
    const unsigned band=maximum<7000?0:maximum<8000?1:maximum<9000?2:3;
    out.redlinePosition=fallback[band];out.dragRedlinePosition=dragFallback[band];
    const unsigned count=band?4:3;
    for(unsigned i=0;i<count;++i)if(redline>=bands[band][i].threshold){
        out.redlinePosition=bands[band][i].position;
        out.dragRedlinePosition=bands[band][i].dragPosition;break;
    }
    out.style=0;out.colours={};
    if(!customization || std::all_of(customization->begin(),customization->end(),[](int part){return part<0;}))return true;
    NativeCarPartResolver parts;
    if(!parts.Load(root,error))return false;
    // HudCustomization::ReadColour58C810 returns zero for an absent part.
    // HudColumnResources58C930 then preserves the FNG track colour.
    out.style=parts.TaggedValue((*customization)[0],NativePackageRegistry::NameHash("HUDINDEX"));
    for(unsigned i=0;i<out.colours.size();++i){
        const int part=(*customization)[i+1];
        if(!parts.Contains(part))continue;
        const auto channel=[&](const char* name){return parts.TaggedValue(part,NativePackageRegistry::NameHash(name))&255u;};
        out.colours[i]=0xff000000u|(channel("RED")<<16)|(channel("GREEN")<<8)|channel("BLUE");
    }
    return true;
}
bool PrepareNativeDragGaugeArt(const std::filesystem::path& root,unsigned ceiling,
        render::TextureArchive& textures,void* device,unsigned& texture,std::string& error) {
    // ResolveHudRpmLine57C000 layout2 uses the format at 8A0EB0, independently
    // of the custom single-race pack. The real streamed images live in DYNTEX.
    char name[32];std::snprintf(name,sizeof name,"DRAG_RPM_%u_LINES",ceiling);
    texture=NativePackageRegistry::NameHash(name);
    if(!textures.Find(texture) && !textures.LoadMatching(root/"GLOBAL/DYNTEX.BIN",std::span(&texture,1),error))return false;
    if(!textures.Find(texture)){error="missing authored drag RPM scale: "+std::string(name);return false;}
    return !device || textures.EnsureImage(device,texture,error);
}
bool PrepareNativeGaugeArt(const std::filesystem::path& root,unsigned style,unsigned ceiling,
                          render::TextureArchive& textures,void* device,NativeGaugeArt& art,std::string& error,
                          bool includeInduction) {
    if(style>=11){error="custom gauge HUDINDEX exceeds its original pack table";return false;}
    const auto key=[&](const char* pattern,unsigned first,unsigned second=~0u) {
        char name[64];
        if(second==~0u)std::snprintf(name,sizeof(name),pattern,first);
        else std::snprintf(name,sizeof(name),pattern,first,second);
        return NativePackageRegistry::NameHash(name);
    };
    art={key("%04u_LINES_%02u",ceiling,style),key("TACH_FILL_%02u",style),key("TACH_NEEDLE_%02u",style)};
    const unsigned required[]{art.lines,art.fill,art.needle,key("TURBO_LINES_%02u",style),key("TURBO_NEEDLE_%02u",style)};
    const std::span<const unsigned> selected(required,includeInduction?5:3);
    if(std::any_of(selected.begin(),selected.end(),[&](unsigned texture){return !textures.Find(texture);})) {
        // CustomizeHudParts::BeginGaugeProbe reads this real external
        // package; the naming pattern is its format, not a list of artwork.
        char name[64];std::snprintf(name,sizeof(name),"HUDS_Custom_%02u.bin",style);
        if(!textures.Load(root/"GLOBAL"/name,error))return false;
    }
    for(unsigned texture:selected) {
        if(!textures.Find(texture)){error="custom gauge pack is missing its authored tachometer texture";return false;}
        if(device && !textures.EnsureImage(device,texture,error))return false;
    }
    return true;
}
}
