#pragma once

#include "core/original.h"

namespace nfs::audio {
struct CodecDecoder;

// Twelve-tap direct-form synthesis over the decoder-owned history/output.
// The turn cell becomes the published F32 result on every sample; loop
// control holds the signed count read after coefficient conversion.
class CodecSynthesisFilter {
public:
    static void Process(CodecDecoder* decoder, int first,
                        volatile unsigned& turnCell);

    // Native 827D27: EAX first, EDI decoder, one mutable stack word, RET0.
    static void Entry(unsigned turns);
};

} // namespace nfs::audio
