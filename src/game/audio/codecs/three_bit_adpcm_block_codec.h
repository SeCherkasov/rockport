#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {
struct __attribute__((may_alias)) ThreeBitAdpcmBlockState {
    unsigned volatile table;
    unsigned volatile parameter;
    unsigned volatile predictorAndIndex;
};
static_assert(sizeof(ThreeBitAdpcmBlockState) == 12);
static_assert(offsetof(ThreeBitAdpcmBlockState, predictorAndIndex) == 8);

// Eight three-bit codes occupy three bytes. Each block starts with the signed
// predictor/index pair; decoding adds reconstructed samples to the mix buffer.
class ThreeBitAdpcmBlockCodec {
public:
    static constexpr int kRejectedBlock = -1;

    static int Encode(void* state, void* output, const short* samples, int count);
    static int DecodeIntoMix(void* unused, int* mix, const void* packed, int bytes);
    static void* Reset(void* state);

private:
    static int EncodeIncoming(volatile unsigned* incoming);
    static int DecodeIncoming(volatile unsigned* incoming);
};
} // namespace nfs::audio
