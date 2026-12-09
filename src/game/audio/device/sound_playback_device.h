#pragma once
#include "core/original.h"
#include <cstddef>

namespace nfs::audio {
struct __attribute__((may_alias)) SoundPlaybackState {
    unsigned gapLimit;
    unsigned char frameBytes;
    unsigned char unk_05[3];
    unsigned previousTick;
    unsigned currentTick;
    unsigned writtenFrame;
    unsigned stalledPolls;
    unsigned lastWriteByte;
    unsigned unk_1c;
    void* device;
    void* primary;
    void* secondary;
    unsigned bufferBytes;
    unsigned bufferFrames;
    int pendingFrames;
    int mixTicks;
    int mixPosition;
};
static_assert(offsetof(SoundPlaybackState, previousTick) == 0x08);
static_assert(offsetof(SoundPlaybackState, currentTick) == 0x0c);
static_assert(offsetof(SoundPlaybackState, writtenFrame) == 0x10);
static_assert(offsetof(SoundPlaybackState, device) == 0x20);
static_assert(offsetof(SoundPlaybackState, secondary) == 0x28);
static_assert(offsetof(SoundPlaybackState, pendingFrames) == 0x34);
static_assert(offsetof(SoundPlaybackState, mixTicks) == 0x38);
static_assert(offsetof(SoundPlaybackState, mixPosition) == 0x3c);
static_assert(sizeof(SoundPlaybackState) == 0x40);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SoundPlaybackState soundPlaybackState;
#endif

[[gnu::always_inline]] inline volatile SoundPlaybackState& PlaybackState() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return soundPlaybackState;
#else
    return *reinterpret_cast<volatile SoundPlaybackState*>(0x009C2288u);
#endif
}

// Singleton ownership of the playback interfaces and their service timeline.
class SoundPlaybackDevice final {
public:
    static void WaitIdle();
    static int CreateBuffer(unsigned channels, unsigned rate);
    static int Release(unsigned owner, int releaseMixer);
    static int Shutdown(unsigned owner);
    static void* Window();
    static int ProbeLayouts(unsigned char* widest, unsigned char* accepted);
    static int Open(void* owner, unsigned announce);
    static void Service();
    static int PlayCursorMilliseconds();
    static void PumpMix(int* cursor, int frames);
private:
    static int CreateBufferIncoming(const volatile unsigned* input);
    static int ReleaseIncoming(const volatile unsigned* input);
    static int ShutdownIncoming(const volatile unsigned* input);
    static int ProbeLayoutsIncoming(const volatile unsigned* input);
    static int OpenIncoming(volatile unsigned* input);
};
} // namespace nfs::audio
