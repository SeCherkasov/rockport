#pragma once
#include <bit>
#include "game/audio/controllers/master_volume_sound_controller.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/runtime/original_data/objects.h"
namespace nfs::audio::mastervolumedetail {
template<class T> T& At(void* base, unsigned offset) { return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset); }
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
inline unsigned Word(const void* address) { unsigned value; asm volatile("movl %1,%0" : "=r"(value) : "m"(*static_cast<const unsigned*>(address)) : "memory"); return value; }
inline unsigned Word(void* object, unsigned offset) { return Word(static_cast<unsigned char*>(object) + offset); }
inline void* Pointer(unsigned address) { return reinterpret_cast<void*>(Word(reinterpret_cast<void*>(address))); }
inline void* Settings() { return reinterpret_cast<void*>(Word(Pointer(NFS_AT_INT(bss_00911FA8)), 0x24)); }
inline float Float(void* object, unsigned offset) { return std::bit_cast<float>(Word(object, offset)); }
inline long double Wide(float value) { return value; }
inline void Publish(MasterVolumeSoundController* self, unsigned offset, unsigned value) {
    auto* output = reinterpret_cast<void*>(Word(self, 0x0c));
    At<volatile unsigned>(output, offset) = value;
}
inline unsigned PoolFlags() { return Word(reinterpret_cast<void*>(NFS_AT_INT(data_008EE558))); }
}  // namespace nfs::audio::mastervolumedetail
