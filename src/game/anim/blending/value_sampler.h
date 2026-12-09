#pragma once
#include "game/anim/blending/rotation_sampler.h"
namespace nfs::anim {
struct ValueClipView {
    const unsigned char* header;
    unsigned short* identifiers;
    unsigned short* times;
    unsigned char* payload;
};
struct DeltaValueSampler {
    ValueClipView* clip;
    unsigned char* decoded{};
    unsigned char* next{};
    unsigned char* coefficients{};
    int cachedKey{-1};
    int cachedNext{-1};
    const unsigned* lastMask{};
    const SamplerAllocator* allocator;
};
void PrepareDeltaValue(DeltaValueSampler&,bool triple);
unsigned char SampleDeltaValue(DeltaValueSampler&,float time,void* output,
                              const unsigned* mask=nullptr);
unsigned char SampleDeltaTriple(DeltaValueSampler&,unsigned timeBits,void* output,
                               const unsigned* mask=nullptr);
}
