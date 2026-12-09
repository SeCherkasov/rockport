#include "game/video/decoder/vp6_macroblock_decoder.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
int DecodePair_807239(void* self);
void DecodeStickPair_807371(void* decoder, short* vector, int kind);
int DecodeToken_80727c(void* context, int slot, int band);
void PickNeighbourPair_8075aa(void* self, int row, int column, unsigned char kind, int* count_out);

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The cell's entry of the vector table at [decoder+0x6F8]: two 16-bit words.
void StoreCell_807b55(void* decoder, int row, int column, short x, short y) {
    short* const table = At<short*>(decoder, 0x6f8);
    const int cell = At<int>(decoder, 0x230) * row + column;
    table[cell * 2] = x;
    table[cell * 2 + 1] = y;
}

// (sum + (sum >= 0) + 1) >> 2, arithmetic (`setge` / `lea` / `sar`).
inline short Average_807b55(int sum) {
    return static_cast<short>((sum + (sum >= 0 ? 1 : 0) + 1) >> 2);
}

}  // namespace

// 0x00807B55, 622 bytes. Decodes the mode and motion of the macroblock at
// (row, column). The neighbour count from 0x008075AA (kind 1) and the
// previous mode at +0x3A0 give the mode (0x0080727C), stored at +0x3A0,
// +0x08 and in the byte map [+0x6F4] at [+0x230] * row + column. Mode 7
// splits the block: four block modes (0x00807239) go to +0x0C..+0x18, 7 to
// +0x1C and +0x20, and each block's vector at +0x24 + 4 * i is zeroed
// (mode 0), taken from +0x3C (3) or +0x40 (4) or decoded (2, 0x00807371),
// any other mode leaving it; the cell gets the last block's vector (+0x30)
// and +0x34/+0x38 the rounded quarter of the sums. Any other mode picks
// one vector -- decoded (2), +0x3C (3), +0x40 (4), decoded after the kind-2
// pair (6), the kind-2 pair's +0x48 (8) or +0x4C (9), else zero -- for the
// cell and for all six blocks, whose modes become the macroblock's. Called
// by 0x00807E3A, which does not read eax. Cdecl, three stack words, bare
// `ret`.
void Vp6MacroblockDecoder::DecodeModeAndMotion(void* decoder, int row, int column) {
    int local;
    short motion[2];
    PickNeighbourPair_8075aa(decoder, row, column, 1,
                                                   &local);
    const int mode = DecodeToken_80727c(
        decoder, At<int>(decoder, 0x3a0), local);
    At<int>(decoder, 0x3a0) = mode;
    At<unsigned char*>(decoder, 0x6f4)[At<int>(decoder, 0x230) * row +
                                        column] =
        static_cast<unsigned char>(mode);
    At<int>(decoder, 0x8) = mode;
    if (mode == 7) {
        At<int>(decoder, 0xc) =
            DecodePair_807239(decoder);
        At<int>(decoder, 0x10) =
            DecodePair_807239(decoder);
        At<int>(decoder, 0x14) =
            DecodePair_807239(decoder);
        const int last =
            DecodePair_807239(decoder);
        At<int>(decoder, 0x1c) = 7;
        At<int>(decoder, 0x20) = 7;
        At<int>(decoder, 0x18) = last;
        int sumX = 0;
        int sumY = 0;
        for (unsigned block = 0; block < 4; ++block) {
            const unsigned vector = 0x24u + block * 4u;
            const int blockMode = At<int>(decoder, 0xcu + block * 4u);
            if (blockMode == 0) {
                At<short>(decoder, vector) = 0;
                At<short>(decoder, vector + 2u) = 0;
            } else if (blockMode == 3) {
                At<short>(decoder, vector) = At<short>(decoder, 0x3c);
                At<short>(decoder, vector + 2u) = At<short>(decoder, 0x3e);
                sumX += At<short>(decoder, 0x3c);
                sumY += At<short>(decoder, 0x3e);
            } else if (blockMode == 4) {
                At<short>(decoder, vector) = At<short>(decoder, 0x40);
                At<short>(decoder, vector + 2u) = At<short>(decoder, 0x42);
                sumX += At<short>(decoder, 0x40);
                sumY += At<short>(decoder, 0x42);
            } else if (blockMode == 2) {
                DecodeStickPair_807371(decoder, motion, 2);
                const short x = motion[0];
                const short y = motion[1];
                At<short>(decoder, vector) = x;
                sumX += x;
                At<short>(decoder, vector + 2u) = y;
                sumY += y;
            }
        }
        const short averageX = Average_807b55(sumX);
        const short averageY = Average_807b55(sumY);
        StoreCell_807b55(decoder, row, column, At<short>(decoder, 0x30),
                         At<short>(decoder, 0x32));
        At<short>(decoder, 0x34) = averageX;
        At<short>(decoder, 0x36) = averageY;
        At<short>(decoder, 0x38) = averageX;
        At<short>(decoder, 0x3a) = averageY;
        return;
    }
    short x;
    short y;
    switch (mode) {
    case 2:
        DecodeStickPair_807371(decoder, motion, 2);
        x = motion[0];
        y = motion[1];
        break;
    case 3:
        x = At<short>(decoder, 0x3c);
        y = At<short>(decoder, 0x3e);
        break;
    case 4:
        x = At<short>(decoder, 0x40);
        y = At<short>(decoder, 0x42);
        break;
    case 6:
        PickNeighbourPair_8075aa(decoder, row, column,
                                                       2, &local);
        DecodeStickPair_807371(decoder, motion, 6);
        x = motion[0];
        y = motion[1];
        break;
    case 8:
        PickNeighbourPair_8075aa(decoder, row, column,
                                                       2, &local);
        x = At<short>(decoder, 0x48);
        y = At<short>(decoder, 0x4a);
        break;
    case 9:
        PickNeighbourPair_8075aa(decoder, row, column,
                                                       2, &local);
        x = At<short>(decoder, 0x4c);
        y = At<short>(decoder, 0x4e);
        break;
    default:
        x = 0;
        y = 0;
        break;
    }
    StoreCell_807b55(decoder, row, column, x, y);
    for (unsigned block = 0; block < 6; ++block) {
        At<short>(decoder, 0x24u + block * 4u) = x;
        At<short>(decoder, 0x26u + block * 4u) = y;
        At<int>(decoder, 0xcu + block * 4u) = mode;
    }
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00807b55, nfs::video::Vp6MacroblockDecoder::DecodeModeAndMotion);
NFS_DIAGNOSTIC_CODE(0x00807b55, nfs::video::Vp6MacroblockDecoder::DecodeModeAndMotion);
