#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {

struct SoundStreamManager {
    unsigned vtable;
    unsigned unk_04;
    unsigned unk_08;
    unsigned unk_0c;
    unsigned char requestedMode;
    unsigned char appliedMode;
    unsigned char unk_12[2];
    void* streams[4];

    void Initialize();
    void Destroy();
    static SoundStreamManager* NFS_THISCALL Delete(SoundStreamManager* self, unsigned flags);
    void* Channel(int index) const;
    void ClaimChannel(void* value, unsigned index);
    void SetChannelMode(unsigned modeWord);
    void BuildBuffers(int mode);
    void PollStreams();
};
static_assert(sizeof(SoundStreamManager) == 0x24);
static_assert(offsetof(SoundStreamManager, vtable) == 0x00);
static_assert(offsetof(SoundStreamManager, unk_04) == 0x04);
static_assert(offsetof(SoundStreamManager, unk_08) == 0x08);
static_assert(offsetof(SoundStreamManager, unk_0c) == 0x0c);
static_assert(offsetof(SoundStreamManager, requestedMode) == 0x10);
static_assert(offsetof(SoundStreamManager, appliedMode) == 0x11);
static_assert(offsetof(SoundStreamManager, unk_12) == 0x12);
static_assert(offsetof(SoundStreamManager, streams) == 0x14);

}  // namespace nfs::audio
