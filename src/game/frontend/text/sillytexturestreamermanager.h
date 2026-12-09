#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::frontend {

struct __attribute__((may_alias)) TextureStreamSlot {
    void* node;
    void* value;
    unsigned char completed;
    unsigned char unk_09[3];
};

// Observed prefix of the existing manager, not its allocation size.
// Load/LoadCallback and the slot lifecycle share the four records at +0x100.
struct SillyTextureStreamerManager {
    char packageName[0x100];
    TextureStreamSlot slots[4];
    unsigned char loading;
    unsigned char packStarted;
    unsigned char unk_132[2];
    int inFlight;

    static SillyTextureStreamerManager* NFS_THISCALL Initialize(
        SillyTextureStreamerManager* self, const char* packageName);
    static void NFS_THISCALL Load(SillyTextureStreamerManager* self, void* value,
                                 void* node);
    static void NFS_THISCALL Unload(SillyTextureStreamerManager* self);
    static void NFS_THISCALL CompleteLoad(SillyTextureStreamerManager* self);
    static void DispatchCompletion(void* self);
    // Native compatibility result of the existing pack-load seam; no success policy.
    static unsigned BeginPackLoad(void* self);

    static void NFS_THISCALL ReleaseValue(SillyTextureStreamerManager* self, void* value);
    static void NFS_THISCALL ReleaseCompleted(SillyTextureStreamerManager* self);
    static unsigned NFS_THISCALL StatusForValue(SillyTextureStreamerManager* self, void* value);

private:
    static unsigned BeginPackLoadBody(SillyTextureStreamerManager* self)
        __attribute__((noipa, force_align_arg_pointer));
    static SillyTextureStreamerManager* InitializeBody(
        SillyTextureStreamerManager* self, const char* packageName)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned LoadFromCells(SillyTextureStreamerManager* self,
                                   volatile unsigned& valueCell,
                                   volatile unsigned& nodeCell)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned UnloadFromCell(SillyTextureStreamerManager* self,
                                    volatile unsigned& scratch)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned CompleteFromCell(SillyTextureStreamerManager* self,
                                      volatile unsigned& scratch)
        __attribute__((noipa, force_align_arg_pointer));
    static void FinishInFlight(SillyTextureStreamerManager* self, unsigned index);
    static volatile TextureStreamSlot& SlotAt(SillyTextureStreamerManager* self,
                                             unsigned index);
    static void ReleaseValueFromCell(SillyTextureStreamerManager* self,
                                     volatile unsigned& valueCell)
        __attribute__((noipa, force_align_arg_pointer));
    static void ReleaseCompletedValues(SillyTextureStreamerManager* self)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned ReadValueStatus(SillyTextureStreamerManager* self, void* value)
        __attribute__((noipa, force_align_arg_pointer));
    static void ClearSlot(volatile TextureStreamSlot& slot);
};

static_assert(sizeof(TextureStreamSlot) == 0xc);
static_assert(offsetof(TextureStreamSlot, node) == 0);
static_assert(offsetof(TextureStreamSlot, value) == 4);
static_assert(offsetof(TextureStreamSlot, completed) == 8);
static_assert(offsetof(SillyTextureStreamerManager, packageName) == 0);
static_assert(offsetof(SillyTextureStreamerManager, slots) == 0x100);
static_assert(offsetof(SillyTextureStreamerManager, loading) == 0x130);
static_assert(offsetof(SillyTextureStreamerManager, packStarted) == 0x131);
static_assert(offsetof(SillyTextureStreamerManager, inFlight) == 0x134);

}  // namespace nfs::frontend
