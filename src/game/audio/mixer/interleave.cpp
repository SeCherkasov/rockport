#include "core/hook.h"

// The interleaver behind the mixer's interleaved output (its one caller is
// 0x008233BC, audio/mixframes.cpp): the mixed channels lie one after another
// from `planes`, `frames` 16-bit samples each, and `order` names which of
// them goes into each slot of an output frame.

namespace nfs::audio {
namespace {

// A word at a signed byte offset, read and written as bytes so that the
// shorts the mixer stored there are not read through another type.
unsigned LoadWord(const unsigned char* base, int offset) {
    unsigned word;
    __builtin_memcpy(&word, base + offset, sizeof word);
    return word;
}

void StoreWord(unsigned char* base, int offset, unsigned word) {
    __builtin_memcpy(base + offset, &word, sizeof word);
}

}  // namespace

// 0x00825C0B, 732 bytes. Cdecl, five words, bare `ret`; eax is not read by
// the caller (0x00823485 reloads it).
//
// Two slots (0x00825C1A, hand-written `pusha`/`pushf` code): two samples of
// each channel per step as one word each, from the end backwards while the
// byte count, 2 * frames, stays above zero after the step of four -- so the
// body runs at least once, and an odd count (or zero) makes the last step
// read and write one pair before the buffers. Four slots (0x00825C63): one
// frame at a time, `frames` of them when above zero. Six slots
// (0x00825CE6): four frames per step, ((frames - 1) >> 2) + 1 steps when
// above zero, so up to three frames past the end. Any other count writes
// nothing. Within a frame the slots are copied in order, each read right
// before its write.
void Interleave_825c0b(int frames, int slots, const unsigned char* order,
                       unsigned char* planes, unsigned char* out) {
    if (slots == 2) {
        const unsigned bytes = static_cast<unsigned>(frames) * 2u;
        unsigned char* const left = planes + order[0] * bytes;
        unsigned char* const right = planes + order[1] * bytes;
        int offset = static_cast<int>(bytes);
        do {
            const unsigned a = LoadWord(left, offset - 4);
            const unsigned b = LoadWord(right, offset - 4);
            StoreWord(out, offset * 2 - 8, (a & 0xffffu) | (b << 16));
            StoreWord(out, offset * 2 - 4, (a >> 16) | (b & 0xffff0000u));
            offset -= 4;
        } while (offset > 0);
        return;
    }
    if (slots == 4) {
        const short* channel[4];
        for (int slot = 0; slot < 4; ++slot) {
            channel[slot] = reinterpret_cast<const short*>(
                planes + order[slot] * static_cast<unsigned>(frames) * 2u);
        }
        if (frames <= 0) {
            return;
        }
        short* target = reinterpret_cast<short*>(out);
        for (int frame = 0; frame < frames; ++frame) {
            target[0] = channel[0][frame];
            target[1] = channel[1][frame];
            target[2] = channel[2][frame];
            target[3] = channel[3][frame];
            target += 4;
        }
        return;
    }
    if (slots == 6) {
        const short* channel[6];
        for (int slot = 0; slot < 6; ++slot) {
            channel[slot] = reinterpret_cast<const short*>(
                planes + order[slot] * static_cast<unsigned>(frames) * 2u);
        }
        if (frames <= 0) {
            return;
        }
        const unsigned steps = ((static_cast<unsigned>(frames) - 1u) >> 2) + 1u;
        short* target = reinterpret_cast<short*>(out);
        int frame = 0;
        for (unsigned step = 0; step < steps; ++step) {
            for (int part = 0; part < 4; ++part) {
                target[0] = channel[0][frame];
                target[1] = channel[1][frame];
                target[2] = channel[2][frame];
                target[3] = channel[3][frame];
                target[4] = channel[4][frame];
                target[5] = channel[5][frame];
                target += 6;
                ++frame;
            }
        }
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00825c0b, nfs::audio::Interleave_825c0b);
NFS_DIAGNOSTIC_CODE(0x00825c0b, nfs::audio::Interleave_825c0b);
