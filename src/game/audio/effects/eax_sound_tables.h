#pragma once

#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/audio/original_data/objects.h"
#endif

namespace nfs::audio {

inline constexpr unsigned kSoundStateManagerSlotCount = 13;
inline constexpr unsigned kNamedSoundBlockCount = 12;
using SoundStateManagerSlotArray = void*[kSoundStateManagerSlotCount];
using NamedSoundBlockArray = void*[kNamedSoundBlockCount];

static_assert(sizeof(SoundStateManagerSlotArray) == 0x34);
static_assert(sizeof(NamedSoundBlockArray) == 0x30);
static_assert(alignof(SoundStateManagerSlotArray) == 4);
static_assert(alignof(NamedSoundBlockArray) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SoundStateManagerSlotArray soundStateManagerSlots __asm__("soundStateManagerSlots");
extern NamedSoundBlockArray namedSoundBlocks __asm__("namedSoundBlocks");
#endif

inline SoundStateManagerSlotArray& SoundStateManagerSlots() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return soundStateManagerSlots;
#else
    return *reinterpret_cast<SoundStateManagerSlotArray*>(NFS_AT(bss_00911F60));
#endif
}

inline NamedSoundBlockArray& NamedSoundBlocks() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return namedSoundBlocks;
#else
    return *reinterpret_cast<NamedSoundBlockArray*>(NFS_AT(bss_00914260));
#endif
}

}  // namespace nfs::audio
