#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/legacy/class_00895b60.h"

// UnpackFrame, zEAXSound.obj.

// 0x0049af00 -- one frame of a packed animation clip unpacked into the
// caller's float array. thiscall, six stack arguments, ret 0x18, and the
// answer is always true. It calls nothing at all: everything it needs is in
// the clip and in the two arrays it is handed.
//
// The clip hangs off self+0x0C. Its byte at +0x12 is how many channels are
// animated and the byte at +0x13 how many are constant; the word at +0x10 is
// how many frames it holds; +0x0C points at a word per channel. Each channel
// owns a thirty-two byte record from clip+0x18 on, and the three floats at
// +0x10 inside that record are the scales that turn the packed shorts back
// into numbers. The frames themselves begin where the records end, three
// shorts per animated channel per frame.
//
// The word per channel does double duty and that is the key to the body: it
// is both the offset into the answer where the channel's three floats go and,
// divided by six, the channel's own number. Only the number goes through the
// division -- into a scratch byte per channel, computed once up front -- and
// the word goes into the answer index untouched.
//
// The bitmap handed in as the third argument says which channels are wanted:
// bit (number & 31) of word (number >> 5). It is also remembered at self+0x14,
// and only written when it differs from what is already there.
//
// A channel the bitmap turns down is skipped -- and skipped *without*
// advancing the read cursor into the frame. That is deliberate, not an
// oversight: the packed frames hold only the channels the bitmap admits, so
// the cursor walks them in step with the ones that are taken.
//
// The fourth argument chooses between two ways of filling the answer. Clear,
// and the frame's shorts are scaled and written out as they are. Set, and the
// next frame is read alongside and the two are mixed by the sixth argument:
// (later - earlier) * amount + earlier, done a component at a time.
//
// Both loops were unrolled by four with a remainder loop behind them; the two
// bodies are the same body and each is written once here. The unrolling is
// visible in one place only -- the constant offsets that address the four
// records of a pass -- and those come out to clip+0x28 plus thirty-two per
// channel either way.
//
// The mixing keeps three roundings and drops three, and the pattern is not
// symmetric: of the earlier frame's three products the first two stay eighty
// bits wide and the third is spilled to a float; of the later frame's, only
// the first stays wide. So the first component is mixed entirely at eighty
// bits, the second mixes a float against a wide value, and the third mixes
// two floats. All three are reproduced as the original has them.
//
// The constant channels come last, from the first four-byte boundary after
// the last frame. They are not scaled and not converted: the original copies
// three raw words, so this does too, through memcpy rather than through a
// float assignment.
//
// The scratch array holds one byte per channel and the original gave it the
// hundred and twenty bytes between its last local and its first argument. It
// is declared at that size here, and the constant loop reads it by its own
// count rather than by the animated one -- which is what the original does,
// and which only holds up while the constant channels are the fewer.
//
// The first argument is never read. It has a slot in `ret 0x18` and nothing
// in the body reaches it.

namespace nfs::anim {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline const float* GainOf(void* clip, int channel) {
    return reinterpret_cast<const float*>(
        static_cast<unsigned char*>(clip) + 0x28 + channel * 0x20);
}

inline bool Wanted(const unsigned* bitmap, unsigned channel) {
    return (bitmap[channel >> 5] & (1u << (channel & 0x1fu))) != 0;
}

}  // namespace

bool NFS_THISCALL UnpackFrame_49af00(void* self, int, float* answer,
                                     const unsigned* bitmap,
                                     unsigned char mixing, int frame,
                                     float amount) {
    auto* const obj = static_cast<::nfs::anim::Class_00895B60*>(self);
    if (obj->field_14 != bitmap) {
        obj->field_14 = bitmap;
    }

    void* const clip = At<void*>(self, 0xc);
    const unsigned short* const words = At<const unsigned short*>(clip, 0xc);
    const int voices = At<unsigned char>(clip, 0x12);
    unsigned char* const frames =
        static_cast<unsigned char*>(clip) + 0x18 + voices * 0x20;

    unsigned char channel[120];
    for (int i = 0; i < voices; ++i) {
        channel[i] = static_cast<unsigned char>(
            static_cast<unsigned>(words[i]) / 6u);
    }

    const short* here =
        reinterpret_cast<const short*>(frames + 6 * (voices * frame));

    if (mixing != 0) {
        const short* next = reinterpret_cast<const short*>(
            frames + 6 * ((frame + 1) * voices));

        for (int j = 0; j < voices; ++j) {
            if (!Wanted(bitmap, channel[j])) {
                continue;
            }
            const float* const gain = GainOf(clip, j);
            const unsigned slot = words[j];

            const long double earlyX =
                static_cast<long double>(static_cast<int>(here[0])) * gain[0];
            const long double earlyY =
                static_cast<long double>(static_cast<int>(here[1])) * gain[1];
            const float earlyZ = static_cast<float>(
                static_cast<long double>(static_cast<int>(here[2])) * gain[2]);
            here += 3;

            const long double lateX =
                static_cast<long double>(static_cast<int>(next[0])) * gain[0];
            const float lateY = static_cast<float>(
                static_cast<long double>(static_cast<int>(next[1])) * gain[1]);
            const float lateZ = static_cast<float>(
                static_cast<long double>(static_cast<int>(next[2])) * gain[2]);
            next += 3;

            answer[slot] = static_cast<float>((lateX - earlyX) * amount + earlyX);
            answer[slot + 1] = static_cast<float>(
                (static_cast<long double>(lateY) - earlyY) * amount + earlyY);
            answer[slot + 2] = static_cast<float>(
                (static_cast<long double>(lateZ) -
                 static_cast<long double>(earlyZ)) * amount + earlyZ);
        }
    } else {
        for (int j = 0; j < voices; ++j) {
            if (!Wanted(bitmap, channel[j])) {
                continue;
            }
            const float* const gain = GainOf(clip, j);
            const unsigned slot = words[j];
            const short* const taken = here;

            // The original writes the first component before it reads the
            // second short. Kept in that order.
            answer[slot] = static_cast<float>(
                static_cast<long double>(static_cast<int>(taken[0])) * gain[0]);
            here += 3;
            answer[slot + 1] = static_cast<float>(
                static_cast<long double>(static_cast<int>(taken[1])) * gain[1]);
            answer[slot + 2] = static_cast<float>(
                static_cast<long double>(static_cast<int>(taken[2])) * gain[2]);
        }
    }

    const int stills = At<unsigned char>(clip, 0x13);
    if (stills > 0) {
        const unsigned short* const stillWords = words + voices;
        const int held = At<unsigned short>(clip, 0x10) * voices;
        const unsigned raw =
            reinterpret_cast<unsigned>(frames) + 6u * static_cast<unsigned>(held) + 3u;
        const unsigned char* still =
            reinterpret_cast<const unsigned char*>(raw & 0xfffffffcu);

        for (int k = 0; k < stills; ++k) {
            if (Wanted(bitmap, channel[k])) {
                const unsigned slot = stillWords[k];
                unsigned kept[3];
                __builtin_memcpy(kept, still, sizeof kept);
                ::nfs::StoreWord(answer, slot * 4u, kept[0]);
                ::nfs::StoreWord(answer, (slot + 1) * 4u, kept[1]);
                ::nfs::StoreWord(answer, (slot + 2) * 4u, kept[2]);
            }
            still += 12;
        }
    }

    return true;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x0049af00, nfs::anim::UnpackFrame_49af00);
NFS_DIAGNOSTIC_CODE(0x0049af00, nfs::anim::UnpackFrame_49af00);
