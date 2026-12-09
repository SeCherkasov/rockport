#include "core/hook.h"
#include "core/original.h"
#include "core/field.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::anim {
bool NFS_THISCALL UnpackFrame_49af00(void* self, int, float* answer, const unsigned* bitmap, unsigned char mixing, int frame, float amount);
}  // namespace nfs::anim



// 0x0049b740 -- the unmasked twin of 0x0049af00. Same clip, same answer, same
// six arguments and the same `ret 0x18`; what it drops is the channel bitmap.
//
// The third argument still names one, and the first thing the body does with
// it is refuse it: if a bitmap is handed in, the whole call is forwarded to
// 0x0049af00 with the arguments passed through untouched, and its answer is
// the answer. Only the null case is unpacked here, and unpacked without a
// single test per channel. That is the whole of the difference: every channel
// of the clip is taken, so the read cursor never has to step over one.
//
// The one thing it does that its twin does not is remember the frame: the
// word at self+0x10 is written before the fork, so the forwarded call records
// it too. Its twin owns self+0x14 -- the bitmap -- and never touches +0x10.
//
// The clip layout is read exactly as 0x0049af00 reads it: clip at self+0x0C,
// a word per channel at clip+0x0C, the animated count in the byte at +0x12
// and the constant count in the byte at +0x13, the frame count in the word at
// +0x10, a thirty-two byte record per channel from clip+0x18, and the three
// scales of a record at +0x10 inside it -- clip+0x28 plus thirty-two per
// channel. The frames follow the records, three shorts per channel per frame.
// The word per channel is the offset into the answer, used as it stands.
//
// The fourth argument chooses between the two fills, as it does there. Clear,
// and the frame's shorts are scaled and written out. Set, and the next frame
// is read alongside and the two are mixed by the sixth argument:
// (later - earlier) * amount + earlier, a component at a time.
//
// Both fills were unrolled by four with a remainder loop behind them, and in
// both the four blocks of a pass differ only in the constant offsets that
// address the records; each body is written once here.
//
// The mixing keeps the asymmetric rounding of the original, which is worth
// spelling out because it is not a slip of the transcription: of the earlier
// frame's three products the first two stay eighty bits wide and the third is
// spilled to a float, and of the later frame's only the first stays wide. So
// the first component is mixed wholly at eighty bits, the second mixes a
// float against a wide value, and the third mixes two floats.
//
// The constant channels come last, from the first four-byte boundary after
// the last frame, three raw words each and no scaling -- copied as bytes here
// because that is what the original copies. There is no mask to consult, so
// unlike its twin this one takes every constant channel there is.
//
// The first two arguments are never read on this path. Both have a slot in
// `ret 0x18`, both are handed on when the call is forwarded, and the original
// reuses their slots as locals once the fork is behind it.

namespace nfs::anim {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The masked twin, called at its address rather than by name: the original
// reaches it through the address, and so must we.
using UnpackMaskedFn = bool NFS_THISCALL(void* self, int unused, float* answer,
                                         const unsigned* bitmap,
                                         unsigned char mixing, int frame,
                                         float amount);

inline const float* GainOf(void* clip, int channel) {
    return reinterpret_cast<const float*>(
        static_cast<unsigned char*>(clip) + 0x28 + channel * 0x20);
}

}  // namespace

bool NFS_THISCALL UnpackFrame_49b740(void* self, int unused, float* answer,
                                     const unsigned* bitmap,
                                     unsigned char mixing, int frame,
                                     float amount) {
    At<unsigned short>(self, 0x10) = static_cast<unsigned short>(frame);

    if (bitmap != nullptr) {
        return ::nfs::Named<UnpackMaskedFn>(&::nfs::anim::UnpackFrame_49af00)(
            self, unused, answer, bitmap, mixing, frame, amount);
    }

    void* const clip = At<void*>(self, 0xc);
    const unsigned short* const words = At<const unsigned short*>(clip, 0xc);
    const int voices = At<unsigned char>(clip, 0x12);
    unsigned char* const frames =
        static_cast<unsigned char*>(clip) + 0x18 + voices * 0x20;

    const short* here =
        reinterpret_cast<const short*>(frames + 6 * (voices * frame));

    if (mixing != 0) {
        const short* next = reinterpret_cast<const short*>(
            frames + 6 * ((frame + 1) * voices));

        for (int j = 0; j < voices; ++j) {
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
        const unsigned raw = reinterpret_cast<unsigned>(frames) +
                             6u * static_cast<unsigned>(held) + 3u;
        const unsigned char* still =
            reinterpret_cast<const unsigned char*>(raw & 0xfffffffcu);

        for (int k = 0; k < stills; ++k) {
            const unsigned slot = stillWords[k];
            unsigned kept[3];
            __builtin_memcpy(kept, still, sizeof kept);
            ::nfs::StoreWord(answer, slot * 4u, kept[0]);
            ::nfs::StoreWord(answer, (slot + 1) * 4u, kept[1]);
            ::nfs::StoreWord(answer, (slot + 2) * 4u, kept[2]);
            still += 12;
        }
    }

    return true;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x0049b740, nfs::anim::UnpackFrame_49b740);
NFS_DIAGNOSTIC_CODE(0x0049b740, nfs::anim::UnpackFrame_49b740);
