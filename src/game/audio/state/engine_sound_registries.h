#pragma once

#include "game/containers/pair_array.h"
#include "game/containers/policy_array.h"

namespace nfs::audio {

// 0x004F2260 returns the eight inline key slots at +0x10.
struct EngineSoundKeyVector {
    volatile unsigned table;
    unsigned* volatile data;
    volatile unsigned capacity;
    volatile unsigned count;
    unsigned storage[8];

    void Open(unsigned dispatch) {
        data = nullptr;
        capacity = 0;
        count = 0;
        table = dispatch;
    }
    unsigned* End(unsigned* begin) const {
        return reinterpret_cast<unsigned*>(reinterpret_cast<unsigned>(begin) +
                                           count * sizeof(unsigned));
    }
};
static_assert(offsetof(EngineSoundKeyVector, data) == 0x04);
static_assert(offsetof(EngineSoundKeyVector, capacity) == 0x08);
static_assert(offsetof(EngineSoundKeyVector, count) == 0x0c);
static_assert(offsetof(EngineSoundKeyVector, storage) == 0x10);
static_assert(sizeof(EngineSoundKeyVector) == 0x30);

// The policies at 0x004F2190 and 0x004F22E0 reserve 24 pairs of words.
struct EngineSoundPairStorage {
    array::pairs::PairVec descriptor;
    unsigned inlinePairs[24][2];
};
static_assert(offsetof(EngineSoundPairStorage, inlinePairs) == 0x10);
static_assert(sizeof(EngineSoundPairStorage) == 0xd0);

// 0x004F2400 can use 15 inline words; the original cell has a longer tail.
struct ProximitySoundSourceStorage {
    array::Array descriptor;
    unsigned inlineWords[15];
    unsigned char unk_4c[12];
};
static_assert(offsetof(ProximitySoundSourceStorage, inlineWords) == 0x10);
static_assert(offsetof(ProximitySoundSourceStorage, unk_4c) == 0x4c);
static_assert(sizeof(ProximitySoundSourceStorage) == 0x58);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern EngineSoundKeyVector pickedSoundKeys __asm__("pickedSoundKeys");
extern EngineSoundKeyVector placedSoundKeys __asm__("placedSoundKeys");
extern EngineSoundPairStorage engineSoundPairStorage __asm__("engineSoundPairStorage");
extern EngineSoundPairStorage assignedSoundOwnerStorage __asm__("assignedSoundOwnerStorage");
extern ProximitySoundSourceStorage proximitySoundSourceStorage __asm__("proximitySoundSourceStorage");
#endif

[[gnu::always_inline]] inline EngineSoundKeyVector& PickedEngineSoundKeys() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return pickedSoundKeys;
#else
    return *reinterpret_cast<EngineSoundKeyVector*>(0x00914614u);
#endif
}

[[gnu::always_inline]] inline EngineSoundKeyVector& PlacedEngineSoundKeys() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return placedSoundKeys;
#else
    return *reinterpret_cast<EngineSoundKeyVector*>(0x009147a4u);
#endif
}

[[gnu::always_inline]] inline array::pairs::PairVec& EngineSoundPairRegistry() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return engineSoundPairStorage.descriptor;
#else
    return reinterpret_cast<EngineSoundPairStorage*>(0x00914660u)->descriptor;
#endif
}

[[gnu::always_inline]] inline array::pairs::PairVec& AssignedSoundOwnerRegistry() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return assignedSoundOwnerStorage.descriptor;
#else
    return reinterpret_cast<EngineSoundPairStorage*>(0x00914958u)->descriptor;
#endif
}

[[gnu::always_inline]] inline array::Array& ProximitySoundSources() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return proximitySoundSourceStorage.descriptor;
#else
    return reinterpret_cast<ProximitySoundSourceStorage*>(0x00914b08u)->descriptor;
#endif
}

}  // namespace nfs::audio
