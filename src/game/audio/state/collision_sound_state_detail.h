#include "game/audio/legacy/cstatemgr_base.h"
#pragma once
#include "game/audio/state/collision_sound_state_manager.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>
namespace nfs::audio {
void* NFS_THISCALL CSTATEMGR_Base_CreateState(void*, unsigned, unsigned);
}
namespace nfs::sweep24 { int GetCollisionPriority(void*); }
namespace nfs::audio::collisionstatedetail {
inline unsigned Word(const void* object, unsigned offset=0) {
    unsigned value;
    asm volatile("movl %1,%0" : "=r"(value) : "m"(*reinterpret_cast<const unsigned*>(static_cast<const unsigned char*>(object)+offset)) : "memory");
    return value;
}
inline unsigned char Byte(const void* object, unsigned offset) {
    unsigned char value;
    asm volatile("movb %1,%0" : "=q"(value) : "m"(*reinterpret_cast<const unsigned char*>(static_cast<const unsigned char*>(object)+offset)) : "memory");
    return value;
}
inline void* Pointer(const void* object, unsigned offset=0) { return reinterpret_cast<void*>(Word(object,offset)); }
inline float Constant(unsigned address) { return std::bit_cast<float>(Word(reinterpret_cast<const void*>(address))); }
}
