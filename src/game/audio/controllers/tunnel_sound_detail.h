#pragma once

#include "game/audio/controllers/tunnel_sound_controller.h"
#include "game/audio/controllers/tunnel_reverb_presets.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio::tunneldetail {
// Borrowed provider layouts have not been promoted to owned controller state.
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
inline float Constant(unsigned address) { return Global<const float>(address); }
template<class T> unsigned LoadBits(const T& value) {
    static_assert(sizeof(T) == 4);
    unsigned result;
    __builtin_memcpy(&result, &value, 4);
    return result;
}
template<class T, class V> void StoreBits(T& target, const V& value) {
    static_assert(sizeof(T) == 4 && sizeof(V) == 4);
    __builtin_memcpy(&target, &value, 4);
}
}  // namespace nfs::audio::tunneldetail
