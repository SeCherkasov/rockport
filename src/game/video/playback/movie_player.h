#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::video {
struct AvPlayer;

// MoviePlayer, as its methods read it. Offsets and types are from the
// bodies at 0x00525F70, 0x00542A40, 0x00542C50; the size is not proven, so
// it is not asserted.
struct MoviePlayer {
    static MoviePlayer* Current();
    static unsigned FirstFrameRequestWord();
    static void PlayCurrent() __attribute__((naked, noipa));
    static void NFS_THISCALL PlayEntry(MoviePlayer* player);
    void Play();
    void Update();
    void FinishState();
    void PresentFrame(void* frame, void* surface, unsigned mode);
    void* field_0;
    void* field_4;
    unsigned char pad_8[0x4];
    void* field_c;
    unsigned char pad_10[0x4];
    unsigned char field_14;
    unsigned char field_15;
    unsigned char pad_16[0x102];
    unsigned field_118;
    unsigned state;
    unsigned nextState;
    unsigned field_124;
    unsigned char field_128;
    unsigned char field_129;
    unsigned char pad_12a[0x2];
    unsigned field_12c;
    unsigned field_130;
    unsigned field_134;
    unsigned field_138;
    unsigned field_13c;
    AvPlayer* avPlayer;
    void* inFlightFrame;
};

static_assert(offsetof(MoviePlayer, field_0) == 0x0);
static_assert(offsetof(MoviePlayer, field_4) == 0x4);
static_assert(offsetof(MoviePlayer, field_c) == 0xc);
static_assert(offsetof(MoviePlayer, field_14) == 0x14);
static_assert(offsetof(MoviePlayer, field_15) == 0x15);
static_assert(offsetof(MoviePlayer, field_118) == 0x118);
static_assert(offsetof(MoviePlayer, state) == 0x11c);
static_assert(offsetof(MoviePlayer, field_124) == 0x124);
static_assert(offsetof(MoviePlayer, field_128) == 0x128);
static_assert(offsetof(MoviePlayer, field_129) == 0x129);
static_assert(offsetof(MoviePlayer, field_12c) == 0x12c);
static_assert(offsetof(MoviePlayer, field_130) == 0x130);
static_assert(offsetof(MoviePlayer, field_134) == 0x134);
static_assert(offsetof(MoviePlayer, field_138) == 0x138);
static_assert(offsetof(MoviePlayer, field_13c) == 0x13c);
static_assert(offsetof(MoviePlayer, avPlayer) == 0x140);
static_assert(offsetof(MoviePlayer, inFlightFrame) == 0x144);

static_assert(offsetof(MoviePlayer, nextState) == 0x120);
}  // namespace nfs::video
