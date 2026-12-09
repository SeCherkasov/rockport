#include "game/video/decoder/vp6_decoder_routines.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

// One step of the VP6 inter prediction, called from PredictBlock_8076a3
// (video/predictblock.cpp, belongs next to it) at 0x008076FE. The three
// routines go through the decoder's routine words: 0x009C6808 (set by
// video/blockroutines.cpp), 0x009C6AA8 and 0x009C6AB4 (video/
// decoderroutines.cpp). The database kept this body in one record with
// the clamp 0x008195B2 (audio/clampvalue.cpp).

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A vector component scaled down by the shift, rounding toward zero:
// `sar` for a positive one, `neg; sar; neg` otherwise (0x00819521,
// 0x00819532). The shift is `cl`, so only its low five bits count.
int ScaleTowardZero(int value, unsigned shift) {
    shift &= 31u;
    if (value > 0) {
        return value >> shift;
    }
    const int magnitude = static_cast<int>(0u - static_cast<unsigned>(value));
    return static_cast<int>(0u - static_cast<unsigned>(magnitude >> shift));
}

}  // namespace

// [0x009C6808]: the block copy, cdecl, four words (source, destination,
// stride, 0x10).
using Copy819507Fn = void(unsigned char* source, unsigned char* destination,
                          int stride, int size);
// [0x009C6AA8] / [0x009C6AB4]: the horizontal and vertical filters, cdecl,
// three words (the filter word, the block, 0x10).

// 0x00819507, 171 bytes (ends at `ret` 0x008195B1). `x` and `y` are
// scaled down by the shift at +0x7C (toward zero); the block that far from
// `reference`, one row and one column before its corner (the stride at
// +0x74 twice plus two back, rows of +0x88), is copied through [0x009C6808]
// into the scratch block at +0x294 with the stride and 0x10. What the
// scaling cut off, (-x)&7 and (-y)&7, picks the filters: a horizontal
// remainder runs [0x009C6AA8] on scratch + remainder + 2, a vertical one
// runs [0x009C6AB4] on scratch + (remainder + 2) * 16; both with the word
// the pointer at +0x13C points to and 0x10. cdecl, bare `ret`.
void Predict_819507(void* decoder, unsigned char* reference, int x, int y) {
    unsigned char* const scratch = At<unsigned char*>(decoder, 0x294);
    const unsigned shift = At<unsigned>(decoder, 0x7c);
    const int column = ScaleTowardZero(x, shift);
    const int row = ScaleTowardZero(y, shift);
    const int stride = At<int>(decoder, 0x74);
    unsigned char* const source = reference +
        (At<int>(decoder, 0x88) * row - (stride * 2 + 2) + column);
    Global<Copy819507Fn*>(NFS_AT(bss_009C6808))(source, scratch, stride, 0x10);
    const int across = (0 - column) & 7;
    const int down = (0 - row) & 7;
    if (across != 0) {
        ::nfs::video::Vp6DecoderRoutines::Current().filterHorizontalPrediction(
            *At<unsigned*>(decoder, 0x13c), scratch + across + 2, 0x10);
    }
    if (down != 0) {
        ::nfs::video::Vp6DecoderRoutines::Current().filterVerticalPrediction(
            *At<unsigned*>(decoder, 0x13c), scratch + ((down + 2) << 4),
            0x10);
    }
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00819507, nfs::video::Predict_819507);
NFS_DIAGNOSTIC_CODE(0x00819507, nfs::video::Predict_819507);
