#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/curves/gain_curve_tables.h"
#include "game/math/scalar/integer_conversion.h"

#include <bit>
#include <cstdint>

// 0x004F18E0: one turn of the voice list, blending each voice between the two
// curve shapes its packed record names.
//
// The object arrives in ecx, nothing follows it on the stack and the original
// ends on a bare `ret`, so it is thiscall with no arguments at all. It is
// reached from 0x004F4270 alone (`audio/mixstate.cpp`), and everything it
// calls that is already ours is audio too: 0x004E42A0 is CurveSample
// (`audio/curveshape.cpp`) and 0x004E4180 is Lookup (`audio/carsfxleaves.cpp`).
//
// Two walks, one after the other.
//
// The first runs only when the two selectors at +0x40 and +0x44 differ. For
// each of the +0x110 records at +0x150 it takes the record's header, scans its
// entries -- eighteen bytes apiece, the low nibble of byte three naming the
// entry -- for the one whose nibble is the selector at +0x44, and writes the
// entry, both selectors and a nought into the record. A scan that runs off the
// end starts again asking for nibble nought instead; that is the whole of the
// fallback, and it is why the search is a loop around a loop.
//
// The second walks the +0x180 pairs at +0x14C. A voice whose byte at +0x3C has
// its low bit clear is silenced -- the four words at +0x8 are set to nought
// and to minus ten thousand -- and everything else goes through the blend:
// two fifteen-bit endpoints are unpacked out of the record, the value the
// record's own selector names is clamped between them, the two ratios go
// through the runtime's `_ftol` at thirty-two thousand seven hundred and
// sixty-seven to the whole, and the two curve samples they pick are mixed by
// the weight measured from the quadrant selected by bits 14 and 15 of the
// published word. The subtraction retains the high bits of the full DWORD.
//
// Six things about the original are worth stating:
//
//  * `push` moves esp, and the offsets around it move with it. At 0x004F1D7A
//    and 0x004F1DE5 `[esp+0x14]` is the slot the rest of the body calls
//    `[esp+0x10]`, because 0x004F1D6D and 0x004F1DD8 pushed the argument slot
//    first. Read as the same slot, the value the body publishes at +0x18 would
//    be a whole number's bits read as a float.
//
//  * 0x004F19F0 is `fst`, not `fstp`: the slot takes the rounded value and the
//    comparisons afterwards go on with the wide one. The first endpoint is
//    clamped wide, the second one rounded, and the two ratios inherit that --
//    the first is truncated from the wide quotient, the second from the
//    rounded one.
//
//  * Every comparison is read by its mask. 0x004F1BB6, 0x004F1BC1, 0x004F1C34,
//    0x004F1C49, 0x004F1E32 are mask 0x41 with `jne`, where only "above" keeps
//    both bits clear; 0x004F1C0C, 0x004F1C21 are mask 0x5 with `jp`, which
//    sends "unordered" along with "not below"; 0x004F1D5E and 0x004F1DC9 are
//    mask 0x41 with `jp`, where "above" and "unordered" go one way and "below"
//    and "equal" the other; 0x004F1E1A is mask 0x44, on whose own side only
//    "equal" is left.
//
//  * The four-way jump table at 0x004F1EA4 is guarded by `cmp ecx,0x3; ja`
//    over a value the body has just masked with three, so the default can
//    never be reached and the `mov ebx,0x8` that feeds it is dead.
//
//  * 0x004EA5B0 ends on `jmp 0x007C4B80`, so its answer is a whole number in
//    eax even though it takes a float; and 0x004E42A0 and 0x004E4180 are both
//    cdecl over whole numbers.
//
//  * The word at +0x1C is compared against nought and set to one before the
//    swing below overwrites it unconditionally. It is written out because the
//    original writes it, not because anything here reads it back.

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/mixer/nfsmixmap.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int Decibels_4ea5b0(float ratio);
}  // namespace nfs::audio



namespace nfs::audio {
namespace {

inline long double Wide(float value) { return value; }

inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// 0x004E42A0, already ours (`audio/curveshape.cpp`): bare ret over three
// stack words.
using SampleFn = int(int, int, int);

// 0x004E4180, already ours (`audio/carsfxleaves.cpp`): bare ret over one.
using LookupFn = int(int);

// 0x004EA5B0: bare ret over one float, and its answer is a whole number --
// the body is a tail jump into the runtime's `_ftol`.
using ScaleFn = int(float);


// 0x004F1926: the scan, and the one retry it allows itself. A pass that ends
// without a match asks again for nibble nought; a second failure leaves the
// original spinning, and nothing here pretends otherwise.
const unsigned char* PickEntry(const unsigned char* entries, int count,
                               int wanted) {
    for (;;) {
        if (count > 0) {
            const unsigned char* scan = entries;
            for (int probe = 0; probe < count; ++probe) {
                if (static_cast<int>(scan[3] & 0xfu) == wanted) {
                    return scan;
                }
                scan += 0x18;
            }
        }
        wanted = 0;
    }
}

// 0x004F18F9: the records at +0x150, each twenty bytes wide.
void PickEntries(void* self) {
    if (At<const int>(self, 0x110u) <= 0) {
        return;
    }
    unsigned char* slot = At<unsigned char*>(self, 0x150u);
    int index = 0;
    do {
        const unsigned char* const header =
            At<const unsigned char*>(slot, 0x0u);
        const unsigned char* const entry = PickEntry(
            header + 4, static_cast<int>(header[3] & 0xfu),
            At<const int>(self, 0x44u));
        At<const unsigned char*>(slot, 0x4u) = entry;
        At<int>(slot, 0xcu) = At<const int>(self, 0x40u);
        At<int>(slot, 0x8u) = At<const int>(self, 0x44u);
        At<int>(slot, 0x10u) = 0;
        slot += 0x14;
        ++index;
    } while (index < At<const int>(self, 0x110u));
}

// 0x004F1BC6 and 0x004F1E83: the voice says nothing this turn. The two places
// differ in one word: the silenced voice at 0x004F1E83 clears the published
// word at +0x8 as well, the one that merely ran off the top does not.
void Silence(void* state, bool clearPublished) {
    At<int>(state, 0xcu) = -10000;
    At<int>(state, 0x10u) = 0;
    if (clearPublished) {
        At<int>(state, 0x8u) = 0;
    }
    At<int>(state, 0x14u) = 0;
}

// 0x004F1D12: how far the voice has left to travel, answered as a whole
// number through 0x004EA5B0 -- or nought when the record asks for it by the
// bit the two paths clear.
long double Travelled(void* state, float span, bool secondForm) {
    void* const voice = At<void*>(state, 0x4u);
    const int flags = At<const int>(voice, 0x3cu);
    const unsigned guard = secondForm ? 0x80000000u : 0x40000000u;
    if ((static_cast<unsigned>(flags) & guard) != 0) {
        At<int>(voice, 0x3cu) =
            static_cast<int>(static_cast<unsigned>(flags) & ~guard);
        return Constant(NFS_AT(sharedFloatZero));
    }

    const unsigned reach = secondForm ? 0x34u : 0x38u;
    const long double sum =
        static_cast<long double>(At<const int>(voice, reach)) *
            Constant(NFS_AT(earlySharedFloat0p01)) +
        span;
    // Mask 0x41 with `jp`: "below" and "equal" take the span instead, and
    // "unordered" stays with "above".
    const long double divisor = sum <= Constant(NFS_AT(sharedFloatZero)) ? Wide(span) : sum;
    const float asked = Narrow(Wide(span) / divisor);
    return ::nfs::Named<ScaleFn>(&::nfs::audio::Decibels_4ea5b0)(asked);
}

// 0x004F1996: one pair of the list at +0x14C.
void StepPair(void* self, unsigned char* pair) {
    void* const state = At<void*>(pair, 0x4u);
    void* const voice = At<void*>(state, 0x4u);
    if ((At<const unsigned char>(voice, 0x3cu) & 1u) == 0) {
        Silence(state, true);
        return;
    }

    const void* const record = At<const void*>(pair, 0x0u);
    const void* const block = At<const void*>(record, 0x4u);
    const int word0 = At<const int>(block, 0x0u);
    const int word1 = At<const int>(block, 0x4u);

    // 0x004F19C4: which of the voice's own two whole numbers is the place
    // along the curve, or the constant minus one when it names neither.
    long double placed;
    const int source = (word0 >> 12) & 0xf;
    if (source == 0) {
        placed = static_cast<long double>(At<const int>(voice, 0x4u)) *
                 Constant(NFS_AT(earlySharedFloat0p01));
    } else if (source == 1) {
        placed = static_cast<long double>(At<const int>(voice, 0x0u)) *
                 Constant(NFS_AT(earlySharedFloat0p01));
    } else {
        placed = Constant(NFS_AT(earlySharedFloatNegativeOne));
    }
    // 0x004F19F0 is `fst`: the slot keeps the rounded place, the work goes on
    // with the wide one.
    volatile float placedSlot = static_cast<float>(placed);
    const float rounded = placedSlot;

    // 0x004F19ED: and which of the voice's two published words is in force.
    std::uint32_t published;
    const int carrier = (word0 >> 8) & 0xf;
    if (carrier == 0) {
        published = At<const std::uint32_t>(voice, 0xcu);
    } else if (carrier == 1) {
        published = At<const std::uint32_t>(voice, 0x8u);
    } else {
        published = 0;
    }
    At<std::uint32_t>(state, 0x8u) = published;

    // 0x004F1A24: bits 14 and 15 of the published word pick which pair of
    // packed endpoints the blend runs between, which nibble of the second
    // record word names the curve, and where the weight is measured from.
    int first = 0;
    int second = 0;
    int turn = 0;
    const std::uint32_t quadrant = (published >> 14) & 3u;
    const std::uint32_t weight = published - (quadrant << 14);
    switch (quadrant) {
        case 0:
            first = At<const int>(block, 0x8u);
            second = At<const int>(block, 0xcu);
            turn = 28;
            break;
        case 1:
            first = At<const int>(block, 0xcu);
            second = At<const int>(block, 0x10u);
            turn = 16;
            break;
        case 2:
            first = At<const int>(block, 0x10u);
            second = At<const int>(block, 0x14u);
            turn = 24;
            break;
        default:
            first = At<const int>(block, 0x14u);
            second = At<const int>(block, 0x8u);
            turn = 20;
            break;
    }

    // Every endpoint is fifteen bits, so the conversion is exact and the
    // `fstp` the original spends on it cannot round.
    const float lowFirst = static_cast<float>(first & 0x7fff);
    const float highFirst = static_cast<float>((first >> 16) & 0x7fff);
    const float lowSecond = static_cast<float>(second & 0x7fff);
    const float highSecond = static_cast<float>((second >> 16) & 0x7fff);
    const int shape = (word1 >> turn) & 0xf;

    // 0x004F1BB0: past the top of both and the voice says nothing.
    if (placed > highFirst && placed > highSecond) {
        Silence(state, false);
        return;
    }

    long double alongFirst = placed;
    if (alongFirst < lowFirst) {
        alongFirst = lowFirst;
    }
    float alongSecond = rounded;
    if (alongSecond < lowSecond) {
        alongSecond = lowSecond;
    }
    if (alongFirst > highFirst) {
        alongFirst = highFirst;
    }
    if (alongSecond > highSecond) {
        alongSecond = highSecond;
    }

    const long double ratioFirst =
        (alongFirst - lowFirst) / (Wide(highFirst) - lowFirst);
    const long double acrossSpan = Wide(highSecond) - lowSecond;
    const float ratioSecond =
        Narrow((Wide(alongSecond) - lowSecond) / acrossSpan);

    const int alongWhole =
        ::nfs::math::IntegerConversion::ToInt32(ratioFirst * Constant(NFS_AT(rdata_008969BC)));
    const int acrossWhole =
        ::nfs::math::IntegerConversion::ToInt32(Wide(ratioSecond) * Constant(NFS_AT(rdata_008969BC)));

    const int sampledFirst =
        ::nfs::CodeAt<SampleFn>(0x004e42a0u)(shape, alongWhole, 0);
    int sampledSecond = 0x7fff;
    if (weight != 0) {
        sampledSecond =
            ::nfs::CodeAt<SampleFn>(0x004e42a0u)(shape, acrossWhole, 0);
    }

    // 0x004F1CC9–0x004F1CE7: LEA and IMUL keep their low 32 bits; SAR
    // interprets those bits as signed before the two contributions are added.
    const std::uint32_t doubled = weight * 2u;
    const auto firstProduct = (0x7fffu - doubled) * static_cast<std::uint32_t>(sampledFirst);
    const auto secondProduct = doubled * static_cast<std::uint32_t>(sampledSecond);
    At<int>(state, 0x10u) = (std::bit_cast<std::int32_t>(firstProduct) >> 15) +
                            (std::bit_cast<std::int32_t>(secondProduct) >> 15);
    At<int>(state, 0xcu) =
        ::nfs::CodeAt<LookupFn>(0x004e4180u)(At<const int>(state, 0x10u));

    // 0x004F1CFC: the low sixteen bits of the second record word are how long
    // the voice has to get there; nought and the turn is over.
    const int remaining = word1 & 0xffff;
    if (remaining == 0) {
        return;
    }
    const float span = static_cast<float>(remaining);

    // 0x004F1D1D: two selectors take the second form of the same walk -- the
    // whole number at +0x0 rather than +0x4, the reach at +0x34 rather than
    // +0x38, and the sign bit rather than the one below it.
    const int mode = At<const int>(self, 0x44u);
    const bool secondForm = mode <= 2 || mode == 4;
    const float held = Narrow(
        static_cast<long double>(
            At<const int>(At<void*>(state, 0x4u), secondForm ? 0x0u : 0x4u)) *
        Constant(NFS_AT(earlySharedFloat0p01)));
    const long double travelled = Travelled(state, span, secondForm);

    // 0x004F1E1A: mask 0x44 leaves "equal" alone on its side.
    if (At<const float>(state, 0x1cu) == Constant(NFS_AT(sharedFloatZero))) {
        ::nfs::StoreWord(state, 0x1cu, 1.0f);
    }

    // 0x004F1E2D: the swing is taken the way round that keeps it positive.
    long double swing;
    if (held > At<const float>(state, 0x18u)) {
        swing = Wide(held) - At<const float>(state, 0x18u);
    } else {
        swing = Wide(At<const float>(state, 0x18u)) - held;
    }
    At<float>(state, 0x1cu) = Narrow(swing);
    // +0x18 is stored as a word here and read as a float above.
    ::nfs::StoreWord(state, 0x18u, held);

    const int carried = At<const int>(state, 0x14u);
    At<int>(state, 0x14u) =
        carried + ::nfs::math::IntegerConversion::ToInt32(
                      (travelled - static_cast<long double>(carried)) *
                      gainCurveStorage.tables.voiceSmoothing);
}

}  // namespace

void NFS_THISCALL StepVoiceCurvePairs_4f18e0(void* self) {
    auto* const obj = static_cast<::nfs::audio::NFSMixMap*>(self);
    if (At<const int>(self, 0x44u) != At<const int>(self, 0x40u)) {
        PickEntries(self);
    }

    if (obj->field_180 <= 0) {
        return;
    }
    unsigned char* pair = obj->field_14c;
    int turn = 0;
    do {
        StepPair(self, pair);
        pair += 8;
        ++turn;
    } while (turn < obj->field_180);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004f18e0, nfs::audio::StepVoiceCurvePairs_4f18e0);
NFS_DIAGNOSTIC_CODE(0x004f18e0, nfs::audio::StepVoiceCurvePairs_4f18e0);
