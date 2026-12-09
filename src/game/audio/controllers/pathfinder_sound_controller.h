#pragma once
#include "game/audio/controllers/sound_controller.h"
#include "core/original.h"

namespace nfs::audio {
// Voice records are borrowed from the caller (native 4c62e0), not allocated here.
struct __attribute__((may_alias)) PathfinderVoice {
    volatile unsigned index;
    volatile unsigned char active;
    volatile unsigned char trackReady;
    unsigned char unk_06[2];
    volatile unsigned char flags;
    unsigned char unk_09[3];
    unsigned char unk_0c[8];
    const char* volatile name;
    unsigned unk_18;
    unsigned char* volatile bank;
    volatile unsigned channelMask;
    volatile unsigned trackKey;
    volatile unsigned taggedChannel;
    union {
        unsigned char unk_2c[0xc];
        struct {
            unsigned char unk_2cPrefix[8];
            void* currentPart;
        };
    };
    volatile unsigned position;
    unsigned clock;
};
struct __attribute__((may_alias)) PathfinderVoiceArguments {
    PathfinderVoice* volatile voice;
    volatile unsigned channel;
    volatile unsigned group;
};
struct __attribute__((may_alias)) PathfinderSoundController {
    SoundController base;
    unsigned unk_20;
    unsigned unk_24;
    void* volatile streams[4];
    unsigned unk_38;
    volatile unsigned voiceCount;

    PathfinderSoundController* Construct();
    void Destroy();
    void DestroyVoices();
    void* Delete(const volatile unsigned& flags);
    static void NFS_THISCALL PublishActiveEntry(PathfinderSoundController*, unsigned);
    static void Configure();
    static void DispatchPursuitEvent(unsigned kind, int detail);
    // Registry callback: cdecl3; the first word is deliberately unused.
    static void PursuitEventEntry(void*, unsigned, int) __attribute__((naked, noipa));
    // Registry callback: cdecl2, both arguments are borrowed opaque addresses.
    static void AnnouncePartUpdate(void* owner, void* part);
    static void Update();
    int GetHandle(unsigned index);
    int InitializeIncoming(volatile PathfinderVoiceArguments& arguments);
    void CreateTrack(unsigned index);
    static void AttachStream(PathfinderVoice* voice);
    void StopVoice(PathfinderVoice* voice);
    void ClearStreams();

    // These two boundaries borrow real incoming cells: registration reads its
    // later words after publication; Send reuses its word as a virtual argument.
    static int NFS_THISCALL InitializeVoice(PathfinderSoundController*,
                                           PathfinderVoice*, unsigned, unsigned);
    static void NFS_THISCALL SendVoice(PathfinderSoundController*, PathfinderVoice*);

private:
    struct PursuitEventFrame;
    static void DispatchPursuitIncoming(PursuitEventFrame*, unsigned, const volatile int*)
        __attribute__((noipa, force_align_arg_pointer));
};
static_assert(sizeof(PathfinderSoundController) == 0x40);
static_assert(offsetof(PathfinderSoundController, streams) == 0x28);
static_assert(offsetof(PathfinderSoundController, voiceCount) == 0x3c);
static_assert(sizeof(PathfinderVoiceArguments) == 12);
static_assert(offsetof(PathfinderVoice, name) == 0x14);
static_assert(offsetof(PathfinderVoice, bank) == 0x1c);
static_assert(offsetof(PathfinderVoice, channelMask) == 0x20);
static_assert(offsetof(PathfinderVoice, trackKey) == 0x24);
static_assert(offsetof(PathfinderVoice, taggedChannel) == 0x28);
static_assert(offsetof(PathfinderVoice, currentPart) == 0x34);
static_assert(sizeof(PathfinderVoice::unk_2c) == 0xc);
static_assert(offsetof(PathfinderVoice, position) == 0x38);
static_assert(offsetof(PathfinderVoice, clock) == 0x3c);
}  // namespace nfs::audio
