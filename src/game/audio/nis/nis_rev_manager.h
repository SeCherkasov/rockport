#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {

// Sixteen count/pointer pairs in the driver's 0x98-byte allocation.
// The twelve-byte sample payload is not interpreted by this owner.
struct NISRevTrack {
    unsigned count;
    const void* samples;
};
struct NISRevManager {
    unsigned vtable;
    void* data;
    NISRevTrack tracks[16];
    unsigned char ready;
    unsigned char unk_89[3];
    void* auxiliary;
    unsigned unk_90;
    unsigned auxiliaryCount;

    NISRevManager* Construct();
    void Destroy();
    NISRevManager* Delete(const volatile unsigned& flags);
    void Open(const volatile unsigned& sceneKey);
    void Close();
    void Start321Reving();
    static void NFS_THISCALL Start321RevingEntry(NISRevManager* self);
    void Update(unsigned stepWord);

private:
    void DecodeTracks(const void* block);
    static void ResetActorIndices();
    static void BindActor(unsigned index);
};
static_assert(sizeof(NISRevTrack) == 8);
static_assert(sizeof(NISRevManager) == 0x98);
static_assert(offsetof(NISRevManager, data) == 4);
static_assert(offsetof(NISRevManager, tracks) == 8);
static_assert(offsetof(NISRevManager, ready) == 0x88);
static_assert(offsetof(NISRevManager, auxiliary) == 0x8c);
static_assert(offsetof(NISRevManager, auxiliaryCount) == 0x94);

struct NISRevManagerSlot {
    NISRevManager* current;
    unsigned char unk_04[0x1c];
};
static_assert(sizeof(NISRevManagerSlot) == 0x20);
static_assert(offsetof(NISRevManagerSlot, current) == 0);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern NISRevManagerSlot nisRevManagerSlot __asm__("nisRevManagerSlot");
#endif

[[gnu::always_inline]] inline NISRevManager*& CurrentNISRevManager() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return nisRevManagerSlot.current;
#else
    return reinterpret_cast<NISRevManagerSlot*>(0x00912100u)->current;
#endif
}

void* NFS_THISCALL ConstructNISRevs_4b43f0(void*);
void NFS_THISCALL DestroyNISRevs_4b4430(void*);
void NFS_THISCALL OpenNISRevs_4b4470(void*, unsigned);
void NFS_THISCALL CloseNISRevs_4b45c0(void*);
void NFS_THISCALL UpdateNISRevs_4c5770(void*, unsigned);

}  // namespace nfs::audio
