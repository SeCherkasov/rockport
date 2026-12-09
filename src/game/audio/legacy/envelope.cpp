#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/curves/gain_curve.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// 0x004E9E70, 597 bytes, stdcall -- `ret 0x4` at five epilogues and one stack
// word, read at 0x004E9E74. Its one caller loads ecx before the call
// (0x004F1876) but nothing in the body ever reads it: the `push ecx` of the
// prologue is MSVC's way of saying `sub esp,4`, and the slot it makes is
// overwritten at 0x004E9ED2.
//
// The argument is a pair: [0] is a handle whose own first word points at the
// record the timings come from, [4] is the envelope's state.
//
// The record gives two twelve-bit times with a shape in the nibble above
// each -- +0x0C for the attack (0x004E9E81, 0x004E9E87) and +0x14 for the
// release (0x004E9E9C, 0x004E9EB4) -- and a signed sixteen-bit pan in the low
// half of +0x04, sign-extended by hand at 0x004E9ED8.
//
// Both times are multiplied by the 16.666 at 0x0089906C. The attack stays on
// the coprocessor stack for the whole body -- every path either stores it,
// divides by it or drops it -- so it is `long double` here. The release is
// spilled to a frame slot with `fstp DWORD` at 0x004E9ECE, which rounds it to
// float, and is read back as a float twice (0x004E9F84, 0x004E9FC6); that is
// what the volatile slot below is for.
//
// The first fork is `fcom` against state+0x00 with mask 0x41 and `jne`
// (0x004E9EE9): only "above" leaves both C3 and C0 clear, so an unordered
// compare takes the same branch as "not above" and the test is plain
// `attack > state+0x00`.
//
// Above, the mode word at *(state+0x10) decides. Mode zero re-arms the
// envelope -- state+0x08 to one, state+0x0C from state+0x18, state+0x00 to
// the attack -- and returns (0x004E9EF6). Anything else asks 0x004E42A0 for
// the attack shape at state+0x00 * 32767 / attack (0x004E9F13).
//
// Not above, mode zero is the release. state+0x04 latches state+0x00 the
// first time through, and "the first time" is state+0x04 still being the zero
// at 0x00890968: mask 0x44 with `jp` at 0x004E9F6F leaves only C3 alone set,
// which is equality, so a NaN there does not latch -- as `==` does not in C++
// either. The gap state+0x00 - state+0x04 is then compared against the
// release with mask 0x41 and `jne` (0x004E9F8A), and a gap past the release
// ends the envelope: four words cleared and state+0x1C at full attenuation.
// Otherwise the release shape is asked about 32767 - gap * 32767 / release.
// The gap is computed twice in the original and never spilled, so both
// computations stay at register width here.
//
// Not above, mode one, and state+0x04 *not* equal to zero (mask 0x44 with
// `jnp` at 0x004EA005 -- the mirror of the test above, so an unordered
// compare lands here rather than there) parks the envelope: state+0x08 to
// one, state+0x00 and state+0x04 cleared, state+0x0C from state+0x18,
// state+0x1C at full attenuation, and it returns.
//
// Every other case (0x004EA039) clears three words, puts the attack into
// state+0x00 and leaves state+0x1C at zero.
//
// The pan chooses which way the sample is counted: negative keeps it,
// non-negative takes 32767 minus it (0x004E9F30, 0x004E9FE0).
//
// The tail (0x004EA056) turns state+0x1C into state+0x18. 32767 minus it is
// scaled by 1/32767 (0x00896AB8) when state+0x08 is set and then either by
// state+0x0C outright or, when the mode word is not zero, across the distance
// from state+0x0C to the pan; with state+0x08 clear it is scaled by 1/32768
// (0x00899068) and the pan instead.
//
// state+0x00 and state+0x04 are each written both as words (0x004E9F79,
// 0x004E9F9E, 0x004EA016) and as floats (0x004E9F0B, 0x004EA04E) and read as
// floats, which is why every store to them goes through StoreWord.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

long double Wide(float value) {
    return static_cast<long double>(value);
}

// 0x004E42A0, cdecl, ours already (curveshape.cpp).

// 0x007C4B80 is __ftol.
int Truncate(long double value) {
    return static_cast<int>(value);
}

int Sample(unsigned shape, int x) {
    return SampleGainCurve(shape, x, 0);
}

}  // namespace

void NFS_THISCALL AdvanceEnvelope_4e9e70(void* /*self*/, void* pair) {
    void* const record = *static_cast<void**>(At<void*>(pair, 0x0));

    const unsigned attackWord = At<unsigned>(record, 0xc);
    const unsigned attackShape = (attackWord >> 12) & 0xfu;
    const int attackTicks = static_cast<int>(attackWord & 0xfffu);

    const unsigned releaseWord = At<unsigned>(record, 0x14);
    const int releaseTicks = static_cast<int>(releaseWord & 0xfffu);
    const unsigned releaseShape = (releaseWord >> 12) & 0xfu;

    const int pan = static_cast<short>(At<unsigned>(record, 0x4));

    const long double perTick = Global<const float>(NFS_AT(rdata_0089906C));
    const long double attack = static_cast<long double>(attackTicks) * perTick;

    // `fstp DWORD` at 0x004E9ECE: the release is rounded where it lands and is
    // read back at that width.
    volatile float releaseSlot =
        static_cast<float>(static_cast<long double>(releaseTicks) * perTick);
    const float release = releaseSlot;

    const long double kFull = Global<const float>(NFS_AT(rdata_008969BC));
    void* const state = At<void*>(pair, 0x4);

    if (attack > At<float>(state, 0x0)) {
        if (At<int>(At<void*>(state, 0x10), 0x0) == 0) {
            At<int>(state, 0x8) = 1;
            At<int>(state, 0xc) = At<int>(state, 0x18);
            ::nfs::StoreWord(state, 0x0, static_cast<float>(attack));
            return;
        }
        const int sample = Sample(
            attackShape, Truncate(Wide(At<float>(state, 0x0)) * kFull / attack));
        At<int>(state, 0x1c) = pan < 0 ? sample : 0x7fff - sample;
    } else {
        const int mode = At<int>(At<void*>(state, 0x10), 0x0);
        if (mode == 0) {
            if (At<float>(state, 0x4) == Global<const float>(NFS_AT(sharedFloatZero))) {
                ::nfs::StoreWord(state, 0x4, At<unsigned>(state, 0x0));
            }
            if (Wide(At<float>(state, 0x0)) - At<float>(state, 0x4) > release) {
                At<int>(state, 0x8) = 0;
                At<int>(state, 0xc) = 0;
                ::nfs::StoreWord(state, 0x0, 0u);
                ::nfs::StoreWord(state, 0x4, 0u);
                At<int>(state, 0x1c) = 0x7fff;
                return;
            }
            const int sample = Sample(
                releaseShape,
                Truncate(kFull -
                         (Wide(At<float>(state, 0x0)) - At<float>(state, 0x4)) *
                             kFull / release));
            At<int>(state, 0x1c) = pan < 0 ? sample : 0x7fff - sample;
        } else if (mode == 1 &&
                   !(At<float>(state, 0x4) ==
                     Global<const float>(NFS_AT(sharedFloatZero)))) {
            At<int>(state, 0x8) = 1;
            ::nfs::StoreWord(state, 0x0, 0u);
            At<int>(state, 0xc) = At<int>(state, 0x18);
            At<int>(state, 0x1c) = 0x7fff;
            ::nfs::StoreWord(state, 0x4, 0u);
            return;
        } else {
            At<int>(state, 0x8) = 0;
            At<int>(state, 0xc) = 0;
            ::nfs::StoreWord(state, 0x4, 0u);
            ::nfs::StoreWord(state, 0x0, static_cast<float>(attack));
            At<int>(state, 0x1c) = 0;
        }
    }

    void* const settled = At<void*>(pair, 0x4);
    long double level =
        kFull - static_cast<long double>(At<int>(settled, 0x1c));
    if (At<int>(settled, 0x8) != 0) {
        level *= Global<const float>(NFS_AT(sharedSigned16NormalizationScale));
        if (At<int>(At<void*>(settled, 0x10), 0x0) == 0) {
            At<int>(settled, 0x18) = Truncate(
                level * static_cast<long double>(At<int>(settled, 0xc)));
        } else {
            const int floorValue = At<int>(settled, 0xc);
            At<int>(settled, 0x18) =
                Truncate(level *
                         static_cast<long double>(pan - floorValue)) +
                floorValue;
        }
    } else {
        At<int>(settled, 0x18) =
            Truncate(level * Global<const float>(NFS_AT(sharedSignedFixed15Unit)) *
                     static_cast<long double>(pan));
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004e9e70, nfs::audio::AdvanceEnvelope_4e9e70);
NFS_DIAGNOSTIC_CODE(0x004e9e70, nfs::audio::AdvanceEnvelope_4e9e70);
