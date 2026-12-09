#pragma once

#include "core/original.h"
#include "game/audio/streams/sound_stream_buffer.h"

namespace nfs::audio {
struct SoundStreamManager;

struct SoundStreamChannel {
    unsigned vtable;
    SoundStreamBuffer stream;
    unsigned unk_20;
    SoundStreamManager* manager;
    int slot;
    int requestMark;
    unsigned unk_30;
    unsigned requestIndex;
    int requestLimit;
    unsigned unk_3c;
    unsigned unk_40;
    unsigned unk_44;
    int requestTags[16];
    unsigned requestWords[16];
    char nameStorage[0x40];
    char* name;
    unsigned char unk_10c[0x18];
    unsigned requestState;
    unsigned requestTag;
    char requestStorage[0x40];
    char* request;
    unsigned char flag;
    unsigned char nativeControlFlag;
    unsigned char unk_172[2];

    void Initialize();
    void InitializeParams(SoundStreamManager* owner);
    int InitializeBuffer(unsigned first, unsigned second, unsigned third, int index);
    void StoreRequest(const char* text, int tag);
    void PushRequest();
    void ClearRequests();
    int AddRequest(const char* text, unsigned tag, unsigned third);
    int Restart(const char* text, unsigned tag);
    void* ReadStatus(void* output) const;
    void Destroy();
    static SoundStreamChannel* NFS_THISCALL Delete(SoundStreamChannel* self, unsigned flags);
};
static_assert(sizeof(SoundStreamChannel) == 0x174);
static_assert(offsetof(SoundStreamChannel, stream) == 0x04);
static_assert(offsetof(SoundStreamChannel, manager) == 0x24);
static_assert(offsetof(SoundStreamChannel, slot) == 0x28);
static_assert(offsetof(SoundStreamChannel, requestMark) == 0x2c);
static_assert(offsetof(SoundStreamChannel, requestIndex) == 0x34);
static_assert(offsetof(SoundStreamChannel, requestLimit) == 0x38);
static_assert(offsetof(SoundStreamChannel, unk_44) == 0x44);
static_assert(offsetof(SoundStreamChannel, requestTags) == 0x48);
static_assert(offsetof(SoundStreamChannel, requestWords) == 0x88);
static_assert(offsetof(SoundStreamChannel, nameStorage) == 0xc8);
static_assert(offsetof(SoundStreamChannel, name) == 0x108);
static_assert(offsetof(SoundStreamChannel, requestState) == 0x124);
static_assert(offsetof(SoundStreamChannel, requestTag) == 0x128);
static_assert(offsetof(SoundStreamChannel, requestStorage) == 0x12c);
static_assert(offsetof(SoundStreamChannel, request) == 0x16c);
static_assert(offsetof(SoundStreamChannel, flag) == 0x170);
static_assert(offsetof(SoundStreamChannel, nativeControlFlag) == 0x171);

}  // namespace nfs::audio
