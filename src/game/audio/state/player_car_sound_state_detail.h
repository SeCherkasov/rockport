#include "game/audio/legacy/cstatemgr_base.h"
#pragma once
#include "game/audio/state/vehicle_sound_registries.h"
#include "game/audio/state/player_car_sound_state_manager.h"
#include "core/hook.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::audio {
void* NFS_THISCALL CSTATEMGR_Base_CreateState(void*, unsigned, unsigned);
}
namespace nfs::audio::playerstatedetail {
template<class T> T& At(void* object, unsigned offset) { return *reinterpret_cast<T*>(static_cast<unsigned char*>(object) + offset); }
inline unsigned Word(const void* object, unsigned offset = 0) {
    unsigned result;
    asm volatile("movl %1,%0" : "=r"(result) : "m"(*reinterpret_cast<const unsigned*>(static_cast<const unsigned char*>(object) + offset)) : "memory");
    return result;
}
inline unsigned GlobalWord(unsigned address) { return Word(reinterpret_cast<void*>(address)); }
inline unsigned PlayerArray() { return GlobalWord(NFS_ADDR(::nfs::audio::PlayerCarSoundRegistry().data)); }
inline unsigned PlayerCount() { return GlobalWord(NFS_ADDR(::nfs::audio::PlayerCarSoundRegistry().count)); }
}
