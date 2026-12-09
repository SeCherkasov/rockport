#pragma once
#include <bit>
namespace nfs::audio {
inline int PhysicsSoundGearLevel(int held,int gear) {
    const unsigned selector=unsigned(gear)-1u;
    int wanted=selector>5?0:selector==0?0xfa0:0x7fff;
    const int upper=std::bit_cast<int>(unsigned(held)+0x3fffu);
    const int lower=std::bit_cast<int>(unsigned(held)-0x3fffu);
    if(wanted>upper)wanted=upper;
    else if(wanted<lower)wanted=lower;
    return wanted;
}
}
