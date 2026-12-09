#pragma once

#include "game/audio/state/marker_sound_state_manager.h"

namespace nfs::audio::marker_detail {

template <class T>
T Read(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace nfs::audio::marker_detail
