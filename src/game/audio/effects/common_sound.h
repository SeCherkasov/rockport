#pragma once

#include <cstddef>

namespace nfs::audio {

struct __attribute__((may_alias)) CommonSound {
    unsigned vtable;
    unsigned char unk_04[0x1c];
    void* temporaryVoice;
    void* radarVoice;
    void* source;
    void* subscription;

    CommonSound* Initialize();
    void Destroy();
    CommonSound* Delete(unsigned flags);
    void AttachSource(void* source, unsigned kind);
    void Start();
    static void StopToken(unsigned token);
    static int Status(unsigned token);
    void Update();
    void HandleMiscSound(void* message);
    int Play(int number);
    int PlayParameters(const void* parameters);
};

static_assert(sizeof(CommonSound) == 0x30);
static_assert(offsetof(CommonSound, temporaryVoice) == 0x20);
static_assert(offsetof(CommonSound, radarVoice) == 0x24);
static_assert(offsetof(CommonSound, source) == 0x28);
static_assert(offsetof(CommonSound, subscription) == 0x2c);

}  // namespace nfs::audio
