#pragma once

#include "game/audio/controllers/physics_sound_controller.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio::physicsdetail {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
inline float Constant(unsigned address) { return Global<const float>(address); }
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
template<class T> unsigned Bits(const T& value) {
    static_assert(sizeof(T) == 4);
    unsigned result;
    __builtin_memcpy(&result, &value, 4);
    return result;
}
template<class T> void Store(T& target, unsigned bits) {
    static_assert(sizeof(T) == 4);
    __builtin_memcpy(&target, &bits, 4);
}
inline long double Wide(float value) { return value; }
}  // namespace nfs::audio::physicsdetail
