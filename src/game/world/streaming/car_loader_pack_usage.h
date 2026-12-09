#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::world {

struct CarSolidPack;

// Borrowed loader slot shared by the texture-pack and skin-layer queues.
struct __attribute__((may_alias)) CarSkinLayerEntry {
    unsigned char unk_00[8];
    void* volatile resourceName;
    volatile unsigned short references;
    volatile unsigned char loadState;
    unsigned char unk_0f;
};
static_assert(offsetof(CarSkinLayerEntry, resourceName) == 0x08);
static_assert(offsetof(CarSkinLayerEntry, references) == 0x0c);
static_assert(offsetof(CarSkinLayerEntry, loadState) == 0x0e);
static_assert(sizeof(CarSkinLayerEntry) == 0x10);
typedef CarSkinLayerEntry* CarSkinLayerPointer __attribute__((may_alias));

class CarLoaderPackUsage {
public:
    static CarSolidPack* NFS_STDCALL ReleaseSolid(CarSolidPack* pack);
    static CarSkinLayerEntry* NFS_STDCALL ReleaseLayer(CarSkinLayerEntry* entry);
    static void NFS_STDCALL ReleaseLayers(CarSkinLayerPointer const* entries,
                                        int count);
    // The unused second word is part of the original four-word ABI.
    static int NFS_STDCALL CollectPending(void** destination, int unused,
                                        CarSkinLayerPointer const* entries,
                                        int count);
    static void NFS_STDCALL CompletePending(CarSkinLayerPointer const* entries,
                                          int count);
};
}  // namespace nfs::world
