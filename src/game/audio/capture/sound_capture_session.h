#pragma once

#include <cstddef>

namespace nfs::audio {

// Shared DirectSound capture ring at 0x009C22C8; lengths are frames.
struct __attribute__((may_alias)) SoundCaptureState {
    void* device;
    void* buffer;
    unsigned ringFrames;
    unsigned blockFrames;
    unsigned capturedFrames;
    unsigned deliveredFrames;
    unsigned lastReadFrame;
    unsigned frameShift;
};
static_assert(sizeof(SoundCaptureState) == 0x20);
static_assert(offsetof(SoundCaptureState, buffer) == 0x04);
static_assert(offsetof(SoundCaptureState, ringFrames) == 0x08);
static_assert(offsetof(SoundCaptureState, blockFrames) == 0x0c);
static_assert(offsetof(SoundCaptureState, capturedFrames) == 0x10);
static_assert(offsetof(SoundCaptureState, deliveredFrames) == 0x14);
static_assert(offsetof(SoundCaptureState, lastReadFrame) == 0x18);
static_assert(offsetof(SoundCaptureState, frameShift) == 0x1c);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SoundCaptureState soundCaptureState __asm__("soundCaptureState");
#endif

class SoundCaptureSession final {
public:
    static int Open(unsigned blockFrames, int bits, int rate);
    static int Read(void* destination);
    static int Close();

    // The native entries borrow their caller's argument cells.
    static int OpenIncoming(const volatile unsigned* input);
    static int ReadIncoming(const volatile unsigned* input);
};

} // namespace nfs::audio
