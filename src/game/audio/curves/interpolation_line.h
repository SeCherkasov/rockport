#pragma once
#include <cstddef>
#include "core/original.h"

namespace nfs::audio {
// Binary layout of the 0x1c-byte interpolation records embedded in sound effects.
struct __attribute__((may_alias)) InterpolationLine {
    float elapsed;
    float duration;
    float from;
    float to;
    int shape;
    float value;
    unsigned char complete;
    unsigned char unk_19[3];

    InterpolationLine* Reset();
    static void NFS_THISCALL Destroy(InterpolationLine*);
    void Initialize(unsigned firstWord, unsigned secondWord, int milliseconds,
                    unsigned shapeWord);
    void Rewind();
    void Advance(unsigned stepWord);
    void AdvanceTo(unsigned stepWord, unsigned targetWord);
};
static_assert(sizeof(InterpolationLine) == 0x1c);
static_assert(offsetof(InterpolationLine, elapsed) == 0);
static_assert(offsetof(InterpolationLine, duration) == 4);
static_assert(offsetof(InterpolationLine, from) == 8);
static_assert(offsetof(InterpolationLine, to) == 0xc);
static_assert(offsetof(InterpolationLine, shape) == 0x10);
static_assert(offsetof(InterpolationLine, value) == 0x14);
static_assert(offsetof(InterpolationLine, complete) == 0x18);
}  // namespace nfs::audio
