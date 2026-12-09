#pragma once

namespace nfs::video {

// The VP6 frame's macroblock pipeline. Each decoder argument is the borrowed
// native state; these operations do not allocate or publish a frame.
class Vp6MacroblockDecoder final {
public:
    static void DecodeModeAndMotion(void* decoder, int row, int column);
    // Native EAX from the sixth block pass is retained at this entry.
    static int DecodePasses(void* decoder, int row, int column);
    static void DecodeBlock(void* decoder, int row, int column, int pass);
};

}  // namespace nfs::video
