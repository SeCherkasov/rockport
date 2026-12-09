#pragma once
#include "core/original.h"
#include <cstddef>

namespace nfs::audio {
struct __attribute__((may_alias)) SoundEffectBoxState {
    unsigned magic;
    int owner;
    union { float gains[6]; unsigned gainBits[6]; };
    int tag;
    unsigned detached;
    int handle;
};
static_assert(sizeof(SoundEffectBoxState) == 0x2c);
static_assert(offsetof(SoundEffectBoxState, owner) == 4);
static_assert(offsetof(SoundEffectBoxState, gains) == 8);
static_assert(offsetof(SoundEffectBoxState, tag) == 0x20);
static_assert(offsetof(SoundEffectBoxState, detached) == 0x24);
static_assert(offsetof(SoundEffectBoxState, handle) == 0x28);

class SoundEffectBox final {
public:
    static int Create(int tag, int owner, void** answer);
    static int NFS_THISCALL Detach(void* self);
    static int NFS_THISCALL SetGain(void* self, float gain);
    static void NFS_THISCALL Destroy(void* self);
    static int NFS_THISCALL Submit(void* self, void* request);
    static int NFS_THISCALL Start(void* self, void* request);
    static int NFS_THISCALL Release(void* self);
    static int CreateIncoming(volatile unsigned* input);
    static int SetGainIncoming(void* self, volatile unsigned* input);
    static int SubmitIncoming(void* self, volatile unsigned* input);
    static int StartIncoming(void* self, volatile unsigned* input);
};
}  // namespace nfs::audio
