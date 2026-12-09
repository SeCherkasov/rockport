#pragma once
#include "game/audio/voices/sample_wrapper.h"
#include "game/audio/voices/sample_registry.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio::sampledetail {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
template<class T> volatile T& At(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
inline unsigned Word(const void* base, unsigned offset = 0) {
    unsigned answer;
    asm volatile("movl (%[base],%[offset]),%[answer]"
       : [answer] "=r"(answer) : [base] "r"(base), [offset] "r"(offset) : "memory");
    return answer;
}
inline int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
inline int Scale(int left, int right) {
    return Signed(static_cast<unsigned>(left) * static_cast<unsigned>(right)) >> 15;
}
inline int Pan(unsigned own, int offset) {
    return Signed(own + static_cast<unsigned>(offset) + 0x10000u) % 0x10000;
}
inline int Clamp(int value, int high) { return value < 0 ? 0 : value > high ? high : value; }
}
