#include "core/hook.h"
#include "core/original.h"

// The row scaler and row filler for a 1:2 scale, which the decoder setup
// (video/decoderroutines.cpp) stores in the slots 0x009C6A9C and
// 0x009C6A8C and ScalePlane_7ff6f0 (video/scaleplane.cpp) calls through
// them. Both are cdecl; a scaler takes four words, a filler three.

namespace nfs::video {

// 0x007FEF19, 54 bytes. Doubles a row: every source byte but the last is
// written followed by the rounded mean of it and the next one,
// (a + b + 1) >> 1; the last is written twice. The count of pairs is
// width - 1, tested once for zero and then counted down (`dec`/`jne`), so
// a width of 0 wraps as in the original. The target width is not read.
// Cdecl, bare `ret`.
void DoubleRow_7fef19(const unsigned char* source, unsigned sourceWidth,
                      unsigned char* target, int targetWidth) {
    static_cast<void>(targetWidth);
    unsigned pairs = sourceWidth - 1u;
    if (pairs != 0u) {
        do {
            const unsigned first = source[0];
            ++source;
            const unsigned second = source[0];
            target[0] = static_cast<unsigned char>(first);
            target[1] = static_cast<unsigned char>((second + first + 1u) >> 1);
            target += 2;
        } while (--pairs != 0u);
    }
    const unsigned char last = source[0];
    target[0] = last;
    target[1] = last;
}

// 0x007FEF4F, 48 bytes. Fills the row between two scaled rows: for each of
// `width` bytes (unsigned, none when 0), the row at target + stride gets
// the rounded mean (a + b + 1) >> 1 of the rows at target + 2 * stride and
// at target, read in that order before each store. Cdecl, bare `ret`.
void FillMiddleRow_7fef4f(unsigned char* target, int stride,
                          unsigned width) {
    unsigned char* out = target + stride;
    const unsigned char* above = target;
    for (unsigned left = width; left != 0u; --left) {
        const unsigned below = out[stride];
        const unsigned top = *above;
        ++above;
        *out = static_cast<unsigned char>((below + top + 1u) >> 1);
        ++out;
    }
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007fef19, nfs::video::DoubleRow_7fef19);
NFS_DIAGNOSTIC_CODE(0x007fef19, nfs::video::DoubleRow_7fef19);
NFS_BIND_CODE(0x007fef4f, nfs::video::FillMiddleRow_7fef4f);
NFS_DIAGNOSTIC_CODE(0x007fef4f, nfs::video::FillMiddleRow_7fef4f);
