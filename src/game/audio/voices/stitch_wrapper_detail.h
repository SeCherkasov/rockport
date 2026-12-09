#pragma once

#include "core/original_data/shared/animation_audio_dispatch/objects.h"

#include "game/audio/voices/stitch_wrapper.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio::stitchdetail {

template<class T>
T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }

template<class T>
volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}

// MOV32 preserves the native fault/read before the subsequent null test.
inline unsigned Word(const void* base, unsigned offset = 0) {
    unsigned result;
    asm volatile("movl (%[base],%[offset]),%[result]"
                 : [result] "=r"(result)
                 : [base] "r"(base), [offset] "r"(offset) : "memory");
    return result;
}

inline void CopySettings(StitchSettings& target, const void* source) {
    target.unk_00 = Word(source, 0);
    target.level = Word(source, 4);
    target.unk_08 = Word(source, 8);
    target.unk_0c = Word(source, 0xc);
    target.unk_10 = Word(source, 0x10);
    target.unk_14 = Word(source, 0x14);
}

inline unsigned OwnTable() { return NFS_AT_INT(rdata_00896AC0, 0x10); }
inline unsigned BaseTable() { return NFS_AT_INT(soundObjectBaseDispatch); }

}  // namespace nfs::audio::stitchdetail
