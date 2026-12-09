#pragma once

#include "core/original.h"

namespace nfs::audio {
struct CodecDecoder;

// The frame-processing part of CodecDecoder: reflection-parameter steps,
// interpolated excitation/history mixing, and direct-form coefficients.
class CodecFrameDecoder {
public:
    static void Decode(CodecDecoder* decoder);
    static void ReflectionToDirect(const float* parameters, float* output);

    // Native 827C9B receives the held parameter pointer in ESI and borrows
    // its sole stack argument as the mutable output-pointer cell.
    static void ReflectionEntry(float* output);

private:
    static void DecodeIncoming(volatile unsigned* incoming);
    static void ReflectionIncoming(const float* parameters,
                                   volatile unsigned* outputCell);
};

} // namespace nfs::audio
