#pragma once
#include "game/car/parts/native_car_part_resolver.h"
#include <cstdint>
#include <cstring>
#include <span>

namespace nfs::frontend::native {
// CodeFor5768A0 and MyCars' AnyRecordCheck58A8D0 mode one. These are
// serialized UnlockRows coordinates, independent of a particular catalog.
inline unsigned NativePartUnlockSlot(unsigned slot) {
    switch(slot) {
    case 23:return 11;case 44:return 12;case 62:return 15;case 63:return 14;
    case 66:case 67:return 13;case 69:return 16;
    case 76:case 78:return 23;
    case 77:case 79:case 80:case 81:case 82:return 40;
    case 83:case 91:return 44;
    case 99:case 100:case 101:case 102:case 103:case 104:
    case 107:case 108:case 109:case 110:case 111:case 112:return 46;
    case 105:case 106:case 113:case 114:return 43;
    case 115:case 123:return 48;
    case 131:return 18;case 132:return 17;default:return 0;
    }
}
inline bool NativeCustomPartAvailable(std::span<const std::uint8_t> profile,
        const NativeCarPartResolver& resolver,unsigned slot,int part) {
    if(part<0)return true;
    unsigned level=resolver.AttachmentLevel(part);
    if(slot==83 || slot==91)level=1;
    else if((slot>=99 && slot<=104)||(slot>=107 && slot<=112))level=2;
    else if(slot==115 || slot==123)level=3;
    if(!level)return true;
    constexpr unsigned rows=0x554d,overrideByte=0xe869;
    const unsigned index=NativePartUnlockSlot(slot);
    if(profile.size()<=overrideByte || profile.size()<=rows+index*8+4)return false;
    unsigned flags=0;std::memcpy(&flags,profile.data()+0x401b,4);
    if((flags&(1u<<14)) || profile[overrideByte])return true;
    return static_cast<std::int8_t>(level)<=static_cast<std::int8_t>(profile[rows+index*8+4]);
}
}
