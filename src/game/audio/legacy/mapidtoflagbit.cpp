#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

// MapIdToFlagBit, zSpeech.obj.

namespace nfs::audio {
// ---------------------------------------------------------------------------
// 0x007018C0. An identifier between 1 and 86 split into the number of a flag
// word and the bit inside it; false, and neither answer written, for anything
// outside that range.
//
// The body in the image is a jump table of eighty-six arms and nothing else:
// every arm writes two immediates and returns 1 in al, and the eighty-fourth
// falls on the same `xor al,al` the out-of-range test does. The pairs were
// read out of the arms themselves rather than guessed, and they turn out to be
// four runs of consecutive bits with three strays:
//
//   1..30  -> word 1, bits 0..29
//   31..61 -> word 2, bits 0..30
//   62,63,85 -> word 4, bits 2, 0, 3
//   64     -> word 8, bit 0
//   65..82 -> word 8, bits 2..19   (bit 1 of word 8 is not handed out)
//   86     -> word 8, bit 20
//   83     -> word 1, bit 30
//   84     -> nothing; the arm points at the default
//
// The one caller of it that can be read, 0x00718390, takes the number out of
// a save record, asks for the pair, and hands both dwords on to the sink at
// 0x00713B20 -- so `word` and `bit` are stored, not tested, and the two runs
// of thirty and thirty-one are two dwords of one bitfield.
bool MapIdToFlagBit_7018c0(int id, unsigned* word, unsigned* bit) {
    if (id >= 1 && id <= 30) {
        *word = 1u;
        *bit = 1u << (id - 1);
        return true;
    }
    if (id >= 31 && id <= 61) {
        *word = 2u;
        *bit = 1u << (id - 31);
        return true;
    }
    if (id == 62) {
        *word = 4u;
        *bit = 0x4u;
        return true;
    }
    if (id == 63) {
        *word = 4u;
        *bit = 0x1u;
        return true;
    }
    if (id == 85) {
        *word = 4u;
        *bit = 0x8u;
        return true;
    }
    if (id == 64) {
        *word = 8u;
        *bit = 0x1u;
        return true;
    }
    if (id >= 65 && id <= 82) {
        // 65 lands on bit 2, not bit 1: the arm for 64 gives bit 0 and the run
        // resumes one bit further up.
        *word = 8u;
        *bit = 1u << (id - 63);
        return true;
    }
    if (id == 86) {
        *word = 8u;
        *bit = 0x100000u;
        return true;
    }
    if (id == 83) {
        *word = 1u;
        *bit = 0x40000000u;
        return true;
    }
    return false;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x007018c0, nfs::audio::MapIdToFlagBit_7018c0);
NFS_DIAGNOSTIC_CODE(0x007018c0, nfs::audio::MapIdToFlagBit_7018c0);
