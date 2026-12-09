#pragma once
#include "game/audio/controllers/engine_sound_controller.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::audio::enginedetail {
template<class T> inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> inline T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
template<class Fn> inline Fn* Slot(void* base, unsigned offset) { return At<Fn*>(*static_cast<void**>(base), offset); }
template<class T> inline void Hold(T& value) { asm volatile("" : "+r"(value) : : "memory"); }
inline long double Wide(float value) { return value; }
inline float FromBits(unsigned bits) { return __builtin_bit_cast(float, bits); }
inline unsigned Bits(float value) { return __builtin_bit_cast(unsigned, value); }
inline float Constant(unsigned address) { return Global<const float>(address); }
inline unsigned RawWord(void* base, unsigned offset) {
    unsigned result;
    asm volatile("movl %1,%0" : "=r"(result) : "m"(At<unsigned>(base, offset)) : "memory");
    return result;
}
inline float Word(void* base, unsigned offset) { return FromBits(RawWord(base, offset)); }
using RateFn = long double NFS_THISCALL(void*);
using TickFn = void NFS_THISCALL(void*);
using WordFn = void NFS_THISCALL(void*, unsigned);
using PointFn = void NFS_THISCALL(void*, const void*);
using QueryFn = unsigned NFS_THISCALL(void*);
struct Quad { unsigned x, y, z, w; };
static_assert(sizeof(Quad) == 16);
}
