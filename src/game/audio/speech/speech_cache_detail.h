#pragma once

#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/speech/speech_cache_owner.h"
#include "game/audio/state/audio_pool_storage.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::audio::cachedetail {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
template<class T> volatile T& At(const void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
inline unsigned Word(const void* base, unsigned offset = 0) {
    unsigned result;
    asm volatile("movl (%[base],%[offset]),%[result]"
      : [result] "=r"(result) : [base] "r"(base), [offset] "r"(offset) : "memory");
    return result;
}
inline unsigned OwnTable() { return NFS_AT_INT(rdata_008B21EC, 0x88); }
inline unsigned SlotTable() { return NFS_AT_INT(rdata_008B21EC, 0x38); }
inline unsigned BaseTable() { return NFS_AT_INT(soundObjectBaseDispatch); }
using Unary = void*(void*);
using PoolRelease = void NFS_THISCALL(void*, void*);
inline void FreeAudio(void* value) {
    CodeAt<PoolRelease>(0x004ac0e0)(::nfs::audio::kPool, value);
}
}
