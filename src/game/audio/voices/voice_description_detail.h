#pragma once
#include "game/audio/voices/voice_description.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/memory/runtime_memory.h"

namespace nfs::audio::description_detail {
template<class T> T& At(void* p,unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(p)+offset);
}
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
template<class Fn> Fn* Slot(void* p,unsigned offset) {
    return At<Fn*>(*static_cast<void**>(p),offset);
}
// DIV is sequenced with the aliased field publications and subsequent reads.
inline unsigned Quotient(unsigned dividend,unsigned divisor) {
    unsigned quotient,remainder;
    asm volatile("xor %%edx,%%edx; div %[divisor]"
      : "=&a"(quotient),"=&d"(remainder) : "0"(dividend),[divisor] "r"(divisor) : "cc","memory");
    return quotient;
}
inline unsigned Remainder(unsigned dividend,unsigned divisor) {
    unsigned quotient,remainder;
    asm volatile("xor %%edx,%%edx; div %[divisor]"
      : "=&a"(quotient),"=&d"(remainder) : "0"(dividend),[divisor] "r"(divisor) : "cc","memory");
    return remainder;
}
inline unsigned OwnTable() { return NFS_AT(rdata_008C5DE8,0x20); }
}
