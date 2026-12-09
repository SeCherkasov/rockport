#include "game/video/decoder/colour_tables.h"
#include <bit>

namespace nfs::video {
namespace {
short ChromaLane(int sample, unsigned coefficient) {
    const volatile float scaled = static_cast<float>(sample) * std::bit_cast<float>(coefficient);
    return static_cast<short>(scaled < 0 ? static_cast<double>(scaled) - 0.5
                                       : static_cast<double>(scaled) + 0.5);
}
}

void BuildColourTables(VideoColourEntry* luma, VideoColourEntry* blue,
                       VideoColourEntry* red, unsigned& swapped) {
    for (short i = 0; i < 256; ++i) {
        const int step = i - 128;
        luma[i] = {{i, i, i, 255}};
        blue[i] = {{ChromaLane(step, 0x3fe2d0e5), ChromaLane(step, 0xbeb02de0), 0, 0}};
        red[i] = {{0, ChromaLane(step, 0xbf36cf42), ChromaLane(step, 0x3fb374bc), 0}};
    }
    swapped = 0;
}
void Pack_7f9173(const unsigned char* luma, const unsigned char* blue,
                 const unsigned char* red, unsigned* destination,
                 const unsigned* end) {
    do {
        const unsigned word = (static_cast<unsigned>(red[0]) << 24) |
                              (static_cast<unsigned>(luma[1]) << 16) |
                              (static_cast<unsigned>(blue[0]) << 8) |
                              static_cast<unsigned>(luma[0]);
        ++red;
        ++blue;
        luma += 2;
        *destination = word;
        ++destination;
    } while (destination != end);
}
} // namespace nfs::video
