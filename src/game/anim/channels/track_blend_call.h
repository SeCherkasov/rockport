#pragma once
#include "core/original.h"
namespace nfs::anim {
// The decompressor's equal-frame arm returns its incoming EAX unchanged.
// These calls supply the witnessed register seed as well as the nine words.
unsigned BlendQuantisedTrack(void* descriptor, unsigned first, int total,
    int from, int to, const void* saved, void* output, int width,
    const unsigned short* indices, float weight, unsigned eaxSeed);
unsigned BlendSelectedTrack(void* descriptor, int from, int to,
    const void* saved, void* output, int width, const unsigned short* indices,
    float weight, int count, const unsigned short* selected, unsigned eaxSeed);
}
