#pragma once

#include "game/audio/banks/stream_bank.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio::streamdetail {
template<class T> volatile T& At(void* p, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(p) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
inline unsigned OwnTable() { return NFS_AT_INT(rdata_00899500, 0x80); }
inline void* Field(void* p, unsigned offset) {
    return static_cast<unsigned char*>(p) + offset;
}
inline int Clamp(int x, int low, int high) {
    return x < low ? low : x > high ? high : x;
}
inline int MultiplyShift15(int a, int b) {
    return static_cast<int>(static_cast<unsigned>(a) * static_cast<unsigned>(b)) >> 15;
}
inline int Subtract(int a, int b) {
    return static_cast<int>(static_cast<unsigned>(a) - static_cast<unsigned>(b));
}
inline float FloatAt(void* p, unsigned offset) {
    return At<float>(p, offset);
}
inline float Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
using Plain = void NFS_THISCALL(void*);
inline unsigned Table(void* p) { return At<unsigned>(p); }
}
