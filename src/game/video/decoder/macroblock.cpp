#include "game/video/decoder/macroblock.h"
#include "game/video/decoder/inverse_transform.h"

namespace nfs::video {
namespace {

template<unsigned Width>
void PublishPlane(const unsigned* plane, unsigned char* out,
                  int stride, const unsigned char (&saturation)[512]) {
    for (unsigned y = 0; y < Width; ++y) {
        for (unsigned x = 0; x < Width; ++x)
            out[x] = saturation[(plane[y * Width + x] >> 16) & 511];
        out += stride;
    }
}

void ReconstructBlock(MadEntropyReader& stream, bool predicted,
                      const unsigned char* source, int stride, unsigned* out,
                      unsigned width) {
    unsigned columns[8][8];
    if (predicted) {
        const unsigned bias = static_cast<unsigned>(stream.Symbol()) * 2 - 128;
        for (unsigned y = 0; y < 8; ++y)
            for (unsigned x = 0; x < 8; ++x)
                out[y * width + x] = (source[y * stride + x] + bias) << 16;
    } else if (stream.Decode(columns)) {
        for (unsigned y = 0; y < 8; ++y)
            for (unsigned x = 0; x < 8; ++x) out[y * width + x] = columns[0][0];
    } else {
        InverseTransformBlock(columns, out, width);
    }
}

} // namespace

void ReconstructMacroblock(MadEntropyReader& stream, bool predicted,
                           const unsigned char* luma, const unsigned char* blue,
                           const unsigned char* red, MadPicturePlanes output,
                           int stride, const unsigned char (&saturation)[512]) {
    const int half = stride >> 1;
    unsigned mask = 0;
    if (predicted) {
        const unsigned bits = stream.PeekBits();
        if (bits & 0xc0000000u) {
            const bool copyAll = bits >> 31;
            mask = copyAll ? 63 : bits >> 24;
            stream.Consume(copyAll ? 1 : 8);
            const int dx = stream.Symbol();
            const int dy = stream.Symbol();
            luma += dy * stride + dx;
            const int chroma = (dy >> 1) * half + (dx >> 1);
            blue += chroma;
            red += chroma;
        } else {
            stream.Consume(2);
        }
    }
    unsigned luminance[256], cb[64], cr[64];
    for (unsigned block = 0; block < 4; ++block) {
        const int x = (block & 1) * 8, y = (block >> 1) * 8;
        ReconstructBlock(stream, mask & (1u << block), mask & (1u << block) ? luma + y * stride + x : nullptr,
                         stride, luminance + y * 16 + x, 16);
    }
    ReconstructBlock(stream, mask & 16, blue, half, cb, 8);
    ReconstructBlock(stream, mask & 32, red, half, cr, 8);
    PublishPlane<16>(luminance, output.luma, stride, saturation);
    PublishPlane<8>(cb, output.blue, half, saturation);
    PublishPlane<8>(cr, output.red, half, saturation);
}
} // namespace nfs::video
