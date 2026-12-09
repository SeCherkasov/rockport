#include "game/frontend/screens/native_visual_decal_catalog.h"
#include "game/frontend/packages/native_package_registry.h"

namespace nfs::frontend::native {
namespace {
unsigned Hash(std::string_view text){return NativePackageRegistry::NameHash(text);}
}
std::span<const NativeDecalRegion> NativeDecalRegions(){
    // CustomizeSubScreen::BuildCategory305 preserves this order.
    static constexpr NativeDecalRegion regions[]{
        {0x501u,0x52ded91du,0x301dedd3u},{0x502u,0xac7937b4u,0x48e6ca49u},
        {0x503u,0xda88b711u,0x34367c86u},{0x504u,0xc9a967c4u,0xddf80259u},
        {0x505u,0x2c710c4du,0x8a7697d6u},{0x506u,0xffa7d360u,0xb1f9b0c9u}};
    return regions;
}
std::array<NativeDecalRegion,6> NativeDecalLocations(unsigned region){
    // BuildCategory50x uses separate left/right door artwork and the same
    // six localized slot labels. Other regions have a single direct entry.
    std::array<NativeDecalRegion,6> result{};
    if(region!=0x503&&region!=0x504)return result;
    const unsigned base=region==0x503?0xfe957f48u:0x2e40eadbu;
    for(unsigned i=0;i<6;++i)result[i]={0x601u+i,base+i,0x7d212cfau+i};
    return result;
}
unsigned NativeDecalSlot(unsigned region,unsigned location){
    // Slot_7A7030: doors expose six locations; all other regions have one.
    switch(region){
    case 0x501:return 0x53;
    case 0x502:return 0x5b;
    case 0x503:return location>=0x601&&location<=0x606?0x63+location-0x601:0x73;
    case 0x504:return location>=0x601&&location<=0x606?0x6b+location-0x601:0x73;
    case 0x505:return 0x73;
    case 0x506:return 0x7b;
    default:return 0x53;
    }
}
bool ReadNativeNumberVariants(const NativeCarPartResolver& resolver,std::string_view model,
        std::array<std::vector<int>,2>& variants,std::string& error){
    // 7B8B80 gathers slots71/72, then filters the catalogue by the same
    // EBB03E66 name used by Sweep; list order is the displayed digit0..9.
    for(unsigned side=0;side<2;++side){
        auto& rows=variants[side];rows.clear();
        const unsigned wanted=Hash(side?"NUMBER_RIGHT":"NUMBER_LEFT");
        for(int part:resolver.Available(model,0x71+side))
            if(resolver.TaggedValue(part,0xebb03e66u)==wanted)rows.push_back(part);
        if(rows.size()!=10){error="Numbers.fng requires ten authored variants on each side";return false;}
    }
    return true;
}
std::vector<int> NativeDecalVariants(const NativeCarPartResolver& resolver,std::string_view model,
        unsigned slot,bool named){
    // PaintSelectionScreen::AppendMatchingPaints (7B83A0): NAME equals
    // the brand in the named palette, or its _WHITE-seeded hash otherwise.
    std::vector<int> out{-1};
    for(int part:resolver.Available(model,slot)){
        unsigned wanted=resolver.TaggedValue(part,0xebb03e66u);
        if(!named)for(unsigned char c:std::string_view("_WHITE"))wanted=wanted*33u+c;
        if(resolver.TaggedValue(part,Hash("NAME"))==wanted)out.push_back(part);
    }
    return out;
}
}
