#pragma once

#include <cstdint>

namespace nfs::car {
// CarRenderDamageState742680/UpdatePartVisibility: authored slot -> zone.
constexpr unsigned NativeDamagePartZone(unsigned slot) {
    switch(slot) {
    case 46:return 0;
    case 49:return 1;
    case 47:return 4;
    case 48:return 5;
    case 50:return 6;
    case 51:return 7;
    default:return 10;
    }
}
struct NativeDamagePartRole {
    bool ordinary=false;
    std::uint8_t damageSlots=0;
    void Include(unsigned slot) {
        if(slot>=46&&slot<=51)damageSlots|=std::uint8_t(1u<<(slot-46));
        else ordinary=true;
    }
    bool Visible(unsigned zones) const {
        if(ordinary)return true;
        for(unsigned slot=46;slot<=51;++slot) {
            if((damageSlots&(1u<<(slot-46)))&&
               ((zones>>(3*NativeDamagePartZone(slot)))&7u))return true;
        }
        return false;
    }
};
}
