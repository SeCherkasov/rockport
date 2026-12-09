#pragma once
#include <bit>
#include "game/audio/controllers/object_position_sound_controller.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::audio::objectpositiondetail {
template<class T> T& At(void* base, unsigned offset) { return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset); }
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
template<class T> void Hold(T& value) { asm volatile("" : "+r"(value) : : "memory"); }
inline long double Wide(float value) { return value; }
inline long double Root(long double value) { long double answer; asm("fsqrt" : "=t"(answer) : "0"(value)); return answer; }
inline float Constant(unsigned address) { return Global<const float>(address); }
inline unsigned RawWord(void* base, unsigned offset) { unsigned value; asm volatile("movl %1,%0" : "=r"(value) : "m"(At<unsigned>(base, offset)) : "memory"); return value; }
inline float ReadFloat(void* base, unsigned offset) { return std::bit_cast<float>(RawWord(base, offset)); }
inline void* Output(ObjectPositionSoundController* self) { return reinterpret_cast<void*>(RawWord(self, 0x0c)); }
using StepFn = void NFS_THISCALL(void*, unsigned);
template<class Fn> Fn* Slot(void* object, unsigned offset) { return At<Fn*>(*static_cast<void**>(object), offset); }
}  // namespace nfs::audio::objectpositiondetail
