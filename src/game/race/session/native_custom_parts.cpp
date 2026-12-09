#include "game/race/session/native_race_completion.h"
#include "game/car/parts/native_car_part_resolver.h"
#include "game/frontend/engine/native_frontend_storage_flow.h"
#include "game/frontend/garage/native_player_car_catalog.h"
#include "game/frontend/garage/native_part_availability.h"
#include <algorithm>
#include <cstring>

namespace nfs::race::native {
bool ApplyNativeCustomParts(const std::filesystem::path& root,std::span<const std::uint8_t> profile,
        unsigned key,std::span<const std::int16_t> parts,std::vector<std::uint8_t>& output,std::string& error) {
    using namespace frontend::native;
    if(profile.size()!=NativeProfileImage::SerializedBytes || parts.size()!=139) {
        error="invalid custom parts transaction";return false;
    }
    NativePlayerCarCatalog catalog;
    if(!catalog.Load(root,profile,error))return false;
    const auto* car=catalog.FindRecord(key);
    if(!car || !(car->flags&4u) || !(car->flags&0xf0000u)) {
        error="custom parts require an allocated custom car record";return false;
    }
    NativeCarPartResolver resolver;
    if(!resolver.Load(root,error))return false;
    for(unsigned slot=0;slot<parts.size();++slot) {
        if(parts[slot]==car->parts[slot])continue;
        if(parts[slot]<-1){error="invalid signed custom part index";return false;}
        if(parts[slot]<0)continue; // The serialized empty optional part.
        if(!NativeCustomPartAvailable(profile,resolver,slot,parts[slot])){error="custom part is locked in this profile";return false;}
        const auto available=resolver.Available(car->modelName,slot);
        if(std::find(available.begin(),available.end(),int(parts[slot]))==available.end()) {
            error="custom part does not belong to the selected car slot";return false;
        }
    }
    constexpr std::size_t database=0x10+0x59f9+4+0x20+0xf0+0x84;
    for(unsigned record=0;record<200;++record) {
        const auto at=database+record*20;
        unsigned recordKey=0;std::memcpy(&recordKey,profile.data()+at,4);
        if(recordKey!=key)continue;
        const unsigned wide=profile[at+16];
        const auto entry=database+0xfa0+wide*0x198;
        if(wide>=75 || profile[entry+0x194]!=wide)break;
        auto next=std::vector<std::uint8_t>(profile.begin(),profile.end());
        // CarCustomizeManager7B6B50 applies MyCars choices to RideInfo's
        // signed indices. Preserve every other wide record byte and cash.
        for(unsigned slot=0;slot<parts.size();++slot) {
            const auto value=static_cast<unsigned short>(parts[slot]);
            next[entry+slot*2]=std::uint8_t(value);
            next[entry+slot*2+1]=std::uint8_t(value>>8);
        }
        if(!NativeProfileImage::Sign(next)){error="cannot sign custom parts profile";return false;}
        output=std::move(next);error.clear();return true;
    }
    error="custom parts wide record is unavailable";return false;
}
}
