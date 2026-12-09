#pragma once
#include "game/audio/vehicle/aems_engine_sound.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::audio::aemsenginedetail {
template<class T> volatile T& At(void* p, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(p) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
inline unsigned OwnTable() { return NFS_AT_INT(rdata_00899500, 0x40); }
inline void* Field(void* p, unsigned offset) {
    return static_cast<unsigned char*>(p) + offset;
}
inline int Clamp(int x, int low, int high) {
    return x < low ? low : x > high ? high : x;
}
inline int Add(int a, int b) {
    return static_cast<int>(static_cast<unsigned>(a) + static_cast<unsigned>(b));
}
inline int MultiplyShift15(int a, int b) {
    return static_cast<int>(static_cast<unsigned>(a) * static_cast<unsigned>(b)) >> 15;
}
inline int Subtract(int a, int b) {
    return static_cast<int>(static_cast<unsigned>(a) - static_cast<unsigned>(b));
}
inline float Constant(unsigned address) {
    return Global<const volatile float>(address);
}
}
