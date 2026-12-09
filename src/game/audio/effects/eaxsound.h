#pragma once

#include "game/audio/streams/stream_manager.h"

#include <cstddef>

namespace nfs::audio {
struct FrontEndSound;
struct CommonSound;

// The 0xA8-byte allocation at 0x004CC3A0 and stores in 0x004AE9A0.
// Unnamed fields and padding retain their original widths and contents.
struct EAXSound {
    using StreamManagerStorage = SoundStreamManager;

    unsigned vtable;
    unsigned char unk_04[8];
    unsigned char unk_0c;
    unsigned char unk_0d;
    unsigned char unk_0e;
    unsigned char unk_0f;
    unsigned char unk_10;
    unsigned char unk_11[0xb];
    unsigned unk_1c;
    unsigned unk_20;
    unsigned unk_24;
    unsigned char unk_28;
    unsigned char unk_29[0x1b];
    unsigned char unk_44;
    unsigned char unk_45;
    unsigned char unk_46[2];
    unsigned secondaryVtable;
    unsigned unk_4c;
    unsigned char unk_50[8];
    // Compatibility views keep the remaining address-bound clients intact.
    union {
        FrontEndSound* frontEnd;
        void* unk_58;
    };
    union {
        CommonSound* common;
        void* unk_5c;
    };
    void* unk_60;
    unsigned unk_64;
    unsigned unk_68;
    unsigned unk_6c;
    unsigned mode;
    unsigned previousMode;
    unsigned unk_78;
    void* driverWrapper;
    union {
        StreamManagerStorage* streamManager;
        void* unk_80;
    };
    void* mainMap;
    void* stitchPlayback;
    unsigned unk_8c;
    unsigned unk_90;
    union {
        void* audioAttributes;
        void* unk_94;
    };
    union {
        void* localeHandle;
        void* unk_98;
    };
    unsigned unk_9c;
    void* unk_a0;
    unsigned signature;

    static EAXSound* Construct(void* storage);
    int ShutdownFrame();
    void ReleaseParts();
    void Destroy();
    static EAXSound* Delete(EAXSound* sound, const volatile unsigned char& flags)
        __attribute__((noipa));
    void SelectLocale();
    void InitializeResources();
    void InitializeInGame();
    void InitializeFrontEnd();
    void StartFrontEnd(unsigned completionWord, unsigned contextWord);
    void BeginInGame(unsigned completionWord, unsigned contextWord);
    void StartNewGamePlay();
    void RestartRace(unsigned flagWord);
    void UnloadFrontEndBanks();
    void UnloadInGameBanks();
    void AttachObject(void* object, int kind, int sub);
};
static_assert(sizeof(EAXSound::StreamManagerStorage) == 0x24);
static_assert(offsetof(EAXSound::StreamManagerStorage, streams) == 0x14);
static_assert(sizeof(EAXSound) == 0xa8);
static_assert(offsetof(EAXSound, vtable) == 0x0);
static_assert(offsetof(EAXSound, secondaryVtable) == 0x48);
static_assert(offsetof(EAXSound, frontEnd) == 0x58);
static_assert(offsetof(EAXSound, common) == 0x5c);
static_assert(offsetof(EAXSound, unk_60) == 0x60);
static_assert(offsetof(EAXSound, unk_64) == 0x64);
static_assert(offsetof(EAXSound, mode) == 0x70);
static_assert(offsetof(EAXSound, previousMode) == 0x74);
static_assert(offsetof(EAXSound, driverWrapper) == 0x7c);
static_assert(offsetof(EAXSound, streamManager) == 0x80);
static_assert(offsetof(EAXSound, mainMap) == 0x84);
static_assert(offsetof(EAXSound, stitchPlayback) == 0x88);
static_assert(offsetof(EAXSound, audioAttributes) == 0x94);
static_assert(offsetof(EAXSound, localeHandle) == 0x98);
static_assert(offsetof(EAXSound, signature) == 0xa4);
static_assert(offsetof(EAXSound, unk_a0) == 0xa0);

}  // namespace nfs::audio
