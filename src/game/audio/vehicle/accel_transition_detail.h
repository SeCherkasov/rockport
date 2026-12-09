#pragma once
#include "game/audio/vehicle/accel_transition_controller.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio::acceldetail {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template<class T> T& At(const void* object, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(const_cast<void*>(object)) + offset);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(At<void*>(object, 0), offset);
}
using RawWord = unsigned __attribute__((may_alias));
inline unsigned Word(const void* cell) {
    return *static_cast<const volatile RawWord*>(cell);
}
inline void Store(void* cell, unsigned value) {
    *static_cast<volatile RawWord*>(cell) = value;
}
inline long double Wide(float value) { return value; }
}  // namespace nfs::audio::acceldetail
