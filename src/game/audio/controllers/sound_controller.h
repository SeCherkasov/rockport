#pragma once
#include <cstddef>
#include "core/original.h"
namespace nfs::audio {
// Observed common prefix of the sound controllers (native 0x004d61d0).
struct __attribute__((may_alias)) SoundController {
    unsigned vtable;
    unsigned unk_04;
    unsigned char unk_08;
    unsigned char unk_09[3];
    int* output;
    unsigned unk_10;
    void* owner;
    void* car;
    unsigned short unk_1c;
    unsigned char unk_1e[2];

    void Initialize();
    unsigned AttachSource(unsigned* source);
    void Destroy();
    void RestoreBaseTable();

    static void NFS_THISCALL DestroyEntry(SoundController*);
    static void NFS_THISCALL RestoreBaseDispatchEntry(SoundController*);
    static unsigned NFS_THISCALL AttachSourceEntry(SoundController*, unsigned*);

    // Default entries inherited by controllers that do not override these slots.
    static void NFS_THISCALL Detach(SoundController*);
    static void NFS_THISCALL UpdateMixerOutputs(SoundController*);
    static void NFS_THISCALL Reset(SoundController*);
};
void NFS_THISCALL DestroyRegisteredSourceController(void* self);

static_assert(sizeof(SoundController) == 0x20);
static_assert(offsetof(SoundController, output) == 0x0c);
static_assert(offsetof(SoundController, unk_10) == 0x10);
static_assert(offsetof(SoundController, owner) == 0x14);
static_assert(offsetof(SoundController, car) == 0x18);
static_assert(offsetof(SoundController, unk_1c) == 0x1c);
}  // namespace nfs::audio
