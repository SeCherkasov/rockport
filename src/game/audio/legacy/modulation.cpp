#include "game/audio/state/audio_clock_state.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Three more per-voice modulators out of the EAXSound run that
// src/game/audio/legacy/oscillator.cpp opens. 0x0081A61D, the low-frequency
// oscillator, sits immediately in front of 0x0081A707 below, and all four
// share one shape: a small object arrives as the single stack word, one
// update's worth of work is done to it, and the answer leaves as a whole
// number that `fistp` -- not a cast -- has rounded under the running control
// word.
//
// The tick length is the same global for all of them: 0x009C1B54, which the
// device writes when it opens and which the oscillator divides its period by.
// Here the envelope subtracts it from what is left of a segment, the delay
// line divides by it to turn milliseconds into slots, and the glide multiplies
// by it to turn a distance into a distance per update.
//
// Rounding is written where the original writes it. `fst` leaves the value on
// the register stack at eighty bits and only puts a rounded copy in memory, so
// each place below either goes on with the wide value or reads the field back,
// exactly as the address says:
//
//   0x00819C6E  fst  [edx+0x4]   the envelope's remaining time -- the compare
//                                against nought that follows uses the WIDE one
//   0x00819DF0  fstp [ebp+0x8]   the delay, rounded before it is made whole
//   0x0081A74F  fst  [ecx+0x4]   the glide's distance -- the division that
//                                follows uses the wide one, and the store is
//                                overwritten four instructions later
//   0x0081A770  fst  [ecx]       the glided value -- the compare against the
//                                target uses the wide one, and the answer is
//                                the field read back
//
// Where an unordered comparison goes is decided by the mask and the branch,
// and the five here are of four different kinds:
//
//   0x00819C79  test ah,0x41 jp   `!(left <= 0)`; a NaN keeps ramping
//   0x0081A71F  test ah,0x44 jp   plain `==`; a NaN is not equal
//   0x0081A77F  test ah,0x1  jne  plain `>=`; a NaN rate falls
//   0x0081A786  test ah,0x41 je   plain `>`; a NaN does not clamp
//   0x0081A7A0  test ah,0x5  jp   plain `<`; a NaN does not clamp
//
// Written as C++ comparisons in that polarity every one of them agrees with
// the original on a NaN of its own accord, which is why none is negated by
// hand except the first.

namespace nfs::audio {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

// `fistp` under the running control word: to nearest, not towards nought.
inline int RoundToInt(float value) {
    int answer;
    __asm__ volatile("fistpl %0" : "=m"(answer) : "t"(value) : "st");
    return answer;
}

// A value that has been through a four-byte slot and come back. The original
// stores and reloads, which rounds; naming the type would not, because at -O3
// GCC is entitled to leave the value on the register stack.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// 0x00819BE2, cdecl, one stack word: it arms the envelope's current segment.
// The segment table starts at +0x18 and each entry is eight bytes -- the
// length first, the level it ends on second.
//
// src/game/video/legacy/releaseheld.cpp carries a replacement for that address, so
// the call names the code that lives there rather than the game's -- `CodeAt`,
// not `OriginalAt`. The original reaches it with `call rel32` from 0x00819C2C
// and 0x00819C94 and carries the envelope through the call in edx, which is
// why the body over there stands behind an NFS_KEEP_EDX thunk.
using ArmFn = void(void* self);

inline void ArmSegment(void* self) {
    ::nfs::CodeAt<ArmFn>(0x00819be2u)(self);
}

}  // namespace

// 0x00819C07 -- 191 bytes, cdecl (plain `ret`), one stack word: the envelope.
//
// The object:
//
//   +0x00  word   how far ahead of itself the command block sits
//   +0x02  byte   the command the last update saw
//   +0x03  byte   which segment is running
//   +0x04  float  how much of that segment is left
//   +0x08  float  how far the level moves per update
//   +0x0C  float  the level
//   +0x10  byte   how many segments there are
//   +0x12  word   the segment to hold on, and its low byte is that segment
//   +0x14  int    the level the envelope starts from, as bits
//   +0x18  ...    the segments, eight bytes each
//
// The command block is named by an offset from the object rather than by a
// pointer, so 0x00819C0F reads the word at +0x00 and adds it to the object.
// Its first word is the command: 1 start, 2 hold, 3 release.
//
// A start that the last update did not already see rewinds to segment nought
// and takes the starting level as it stands -- 0x00819C28 copies the four
// bytes at +0x14 into +0x0C without touching the coprocessor, which is why
// that one store goes through StoreWord: everything below reads +0x0C as a
// float, and at -O3 a plain word store there is one the float loads are
// allowed not to see.
int SNDAEMSI_updateenvelope(void* self) {
    unsigned char* const command =
        static_cast<unsigned char*>(self) + At<unsigned short>(self, 0x00);
    const int code = *reinterpret_cast<const int*>(command);

    if (code == 1 && At<unsigned char>(self, 0x02) == 0) {
        At<unsigned char>(self, 0x03) = 0;
        ::nfs::StoreWord(self, 0x0c, At<unsigned>(self, 0x14));
        ArmSegment(self);
    } else if (code == 3 && At<unsigned char>(self, 0x02) != 3 &&
               static_cast<short>(At<unsigned char>(self, 0x03)) <
                   At<short>(self, 0x12)) {
        // A release that has not reached the hold point yet jumps to it.
        At<unsigned char>(self, 0x03) = At<unsigned char>(self, 0x12);
        ArmSegment(self);
    } else if (code == 1 || code == 3) {
        const unsigned char segment = At<unsigned char>(self, 0x03);
        const unsigned char count = At<unsigned char>(self, 0x10);
        if (segment < count) {
            // 0x00819C6E stores the shortened remainder but goes on with the
            // eighty-bit one, so the test below is the wide value against
            // nought.
            const long double left = static_cast<long double>(
                                         At<float>(self, 0x04)) -
                                     ::nfs::audio::AudioUpdateRate();
            At<float>(self, 0x04) = static_cast<float>(left);
            if (!(left <= 0.0L)) {
                At<float>(self, 0x0c) = static_cast<float>(
                    static_cast<long double>(At<float>(self, 0x08)) +
                    At<float>(self, 0x0c));
            } else {
                // The segment ran out: the level snaps to the one the segment
                // ends on, and the next segment is armed unless there is none.
                At<float>(self, 0x0c) =
                    At<float>(self, 0x1c + segment * 8u);
                const unsigned char next =
                    static_cast<unsigned char>(segment + 1);
                At<unsigned char>(self, 0x03) = next;
                if (next >= count) {
                    At<float>(self, 0x0c) = 0.0f;
                } else {
                    ArmSegment(self);
                }
            }
        } else {
            // Past the last segment: 0x00819C63 falls into the same tail that
            // an unknown command reaches, and `code` there is 1 or 3.
            At<float>(self, 0x0c) = 0.0f;
        }
    } else if (code != 2) {
        // Anything that is not start, hold or release silences the envelope.
        At<float>(self, 0x0c) = 0.0f;
    }

    At<unsigned char>(self, 0x02) = *command;
    return RoundToInt(At<float>(self, 0x0c));
}

// 0x00819DC6 -- 145 bytes, cdecl (plain `ret`), one stack word: the delay
// line. It puts one word into the ring and takes one out, and the distance
// between the two cursors is the delay.
//
//   +0x00  word   how far ahead of itself the command block sits
//   +0x02  word   how many slots the ring has
//   +0x04  word   where the next word goes in
//   +0x06  word   where the next word comes out
//   +0x08  int    the delay the cursors were last set for
//   +0x0C  ...    the slots, one word each
//
// The command block carries the word to store at +0x00 and the wanted delay
// in milliseconds at +0x04. A delay that has changed since the last update
// moves the writing cursor -- and only the writing cursor -- so that it runs
// that many slots ahead of the reading one. 0x00819DE5 clamps a negative
// delay to nought in the command block itself, not in a copy.
//
// The two cursors do not wrap the same way, and that is the original's doing:
// 0x00819E23 takes the length off the writing one, 0x00819E30 puts the
// reading one back to nought.
int SNDAEMSI_updatedelayline(void* self) {
    unsigned char* const command =
        static_cast<unsigned char*>(self) + At<unsigned short>(self, 0x00);
    int* const wanted = reinterpret_cast<int*>(command + 4);

    if (*wanted != At<int>(self, 0x08)) {
        At<int>(self, 0x08) = *wanted;
        if (*wanted < 0) {
            *wanted = 0;
        }
        const int slots =
            RoundToInt(Narrow(static_cast<long double>(*wanted) /
                              ::nfs::audio::AudioUpdateRate()));
        const int length = At<unsigned short>(self, 0x02);
        const int ahead = slots < length ? slots : length - 1;
        At<unsigned short>(self, 0x04) = static_cast<unsigned short>(
            At<unsigned short>(self, 0x06) + ahead);
    }

    const unsigned length = At<unsigned short>(self, 0x02);
    const unsigned write = At<unsigned short>(self, 0x04);
    if (write >= length) {
        At<unsigned short>(self, 0x04) =
            static_cast<unsigned short>(write - length);
    }
    if (At<unsigned short>(self, 0x06) >= length) {
        At<unsigned short>(self, 0x06) = 0;
    }

    const int incoming = *reinterpret_cast<const int*>(command);
    At<int>(self, 0x0c + At<unsigned short>(self, 0x04) * 4u) = incoming;
    const int outgoing =
        At<int>(self, 0x0c + At<unsigned short>(self, 0x06) * 4u);
    At<unsigned short>(self, 0x04) =
        static_cast<unsigned short>(At<unsigned short>(self, 0x04) + 1);
    At<unsigned short>(self, 0x06) =
        static_cast<unsigned short>(At<unsigned short>(self, 0x06) + 1);
    return outgoing;
}

// 0x0081A707 -- 159 bytes, cdecl (plain `ret`), one stack word: the glide. It
// walks a value towards a whole-number target over a fixed number of updates
// and answers where it has got to.
//
//   +0x00  float  where the value is
//   +0x04  float  how far it moves per update
//   +0x08  int    the target the rate was worked out for
//   +0x0C  int    the number of updates that rate was worked out for
//   +0x10  int    the number of updates asked for
//   +0x14  int    how many updates this call is worth
//   +0x18  int    the target
//
// A target the value has already reached is answered straight back. The rate
// is worked out again whenever the target or the length has moved, and a
// length of nought or less means there is no glide at all: 0x0081A745 puts the
// value on the target and leaves.
//
// The two constants the rate goes through are the tick length and 0x00897670,
// which is 1/4096; the product is left to right because the original's two
// `fmul` are.
int SNDAEMSI_updateramp(void* self) {
    const int target = At<int>(self, 0x18);
    const long double wanted = target;

    if (wanted == At<float>(self, 0x00)) {
        return target;
    }

    if (target != At<int>(self, 0x08) ||
        At<int>(self, 0x10) != At<int>(self, 0x0c)) {
        const int updates = At<int>(self, 0x10);
        At<int>(self, 0x08) = target;
        At<int>(self, 0x0c) = updates;
        if (updates <= 0) {
            At<float>(self, 0x00) = static_cast<float>(wanted);
            return target;
        }
        // 0x0081A74F stores the distance and goes on with the eighty-bit one;
        // the store is overwritten by 0x0081A763 four instructions later.
        const long double distance = wanted - At<float>(self, 0x00);
        At<float>(self, 0x04) = static_cast<float>(distance);
        At<float>(self, 0x04) = static_cast<float>(
            distance / updates * ::nfs::audio::AudioUpdateRate() *
            Global<const float>(NFS_AT(rdata_00897670)));
    }

    const long double moved =
        static_cast<long double>(At<int>(self, 0x14)) * At<float>(self, 0x04) +
        At<float>(self, 0x00);
    At<float>(self, 0x00) = static_cast<float>(moved);

    if (!(At<float>(self, 0x04) >= 0.0f)) {
        if (moved < wanted) {
            At<float>(self, 0x00) = static_cast<float>(wanted);
        }
    } else if (moved > wanted) {
        At<float>(self, 0x00) = static_cast<float>(wanted);
    }

    return RoundToInt(At<float>(self, 0x00));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00819c07, nfs::audio::SNDAEMSI_updateenvelope);
NFS_DIAGNOSTIC_CODE(0x00819c07, nfs::audio::SNDAEMSI_updateenvelope);
NFS_BIND_CODE(0x00819dc6, nfs::audio::SNDAEMSI_updatedelayline);
NFS_DIAGNOSTIC_CODE(0x00819dc6, nfs::audio::SNDAEMSI_updatedelayline);
NFS_BIND_CODE(0x0081a707, nfs::audio::SNDAEMSI_updateramp);
NFS_DIAGNOSTIC_CODE(0x0081a707, nfs::audio::SNDAEMSI_updateramp);
