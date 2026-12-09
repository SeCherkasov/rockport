#pragma once

#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/voices/stitch_playback.h"
#include "game/audio/voices/stitch_playback_banks.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio::playbackdetail {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
template<class T> volatile T& At(const void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
inline unsigned Word(const void* object, unsigned offset = 0) {
    unsigned value;
    asm volatile("movl (%[object],%[offset]),%[value]"
      : [value] "=r"(value) : [object] "r"(object), [offset] "r"(offset) : "memory");
    return value;
}
inline unsigned OwnTable() { return NFS_AT_INT(rdata_0089765C, 0x10); }
inline unsigned BaseTable() { return NFS_AT_INT(soundObjectBaseDispatch); }
}
