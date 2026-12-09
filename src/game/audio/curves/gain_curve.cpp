#include "game/audio/curves/gain_curve.h"
#include "game/audio/curves/gain_curve_tables.h"
#include "core/hook.h"
#include "core/original.h"
#if !defined(__x86_64__)
#include "game/audio/original_data/objects.h"
#endif

#include <bit>
#include <cstdint>
#include <optional>

// 0x004E42A0 -- the shape table of the sequencer's envelopes and sweeps.
// cdecl, bare `ret`, three stack words, thirteen call sites and a recursion of
// its own.
//
// It answers one point of one of ten curves. The point is a fifteen-bit
// amplitude, 0x7FFF meaning full scale; the third argument turns the answer
// into hundredths of a decibel instead, through the pattern-to-decibel table
// at 0x004E4180, with a floor of -10000 for silence.
//
// The ten shapes are five pairs. The even member is the shape proper and the
// odd one is its mirror, and the mirror is written twice over -- once for each
// of the two answer domains -- because the two mirrors are not the same
// operation. In amplitude, mirroring means reading the shape at 0x7FFF-x; in
// decibels it means negating what the shape answers. The original expresses
// the first by rewriting its own arguments and jumping back into the switch,
// which is why the body below is a loop and not a plain switch.
//
//   0, 1  the table at 0x008F1550, walked forwards
//   4, 5  the same table walked backwards and turned upside down
//   2, 3  shape 0 squared -- doubled, in decibels
//   6, 7  shape 4 squared
//   8, 9  the straight line
//
// Two things in the interpolation look wrong and are the original's:
//
//   * the index takes six bits of x (0x004E435A) but the fraction takes only
//     four of them, bits one to four (`and ecx,0x1e` at 0x004E4373), so a
//     sixty-four-wide step is interpolated over its lower half in fifteen
//     places and then jumps;
//   * the fraction is padded below with ones (`or ecx,0x3ff`), so it never
//     reaches nought and the answer at a table point is already past it.
//
// The zero entry of the table ends shape 0 early: a table word of nought is
// not interpolated at all, it is the answer. Shape 4 has no such test.

namespace nfs::audio {
namespace {

// The fraction the interpolation multiplies by: four bits of x, padded.
inline int Fraction(int x) { return ((x & 0x1e) << 9) | 0x3ff; }

constexpr int kFullScale = 0x7fff;
constexpr int kSilence = -10000;   // 0xFFFFD8F0
constexpr int kFloor = -9600;      // 0xFFFFDA80

// Wide inputs can select raw table words outside the Q15 amplitude range.
// Stock 0x004E4379–0x004E4387 and 0x004E43DD–0x004E43FF keep the low
// 32 bits of the differences and product before the arithmetic shift.
int InterpolateWord(std::uint32_t low, std::uint32_t high, int x) {
    const auto product = (high - low) * static_cast<std::uint32_t>(Fraction(x));
    const auto delta = std::bit_cast<std::int32_t>(product) >> 15;
    return std::bit_cast<std::int32_t>(low + static_cast<std::uint32_t>(delta));
}

int ReflectInput(int x) {
    return std::bit_cast<std::int32_t>(
        static_cast<std::uint32_t>(kFullScale) - static_cast<std::uint32_t>(x));
}

// 0x004E4403. The tail both table shapes share: hand the amplitude on as it
// is, or convert it and hold it above the floor.
std::optional<int> TryLookupPatternDecibels(unsigned pattern);

std::optional<int> Publish(int amplitude, unsigned char decibels) {
    if (decibels == 0) {
        return amplitude;
    }
    const auto converted = TryLookupPatternDecibels(static_cast<unsigned>(amplitude));
    if (!converted)
        return std::nullopt;
    return *converted >= kFloor ? *converted : kSilence;
}

// 0x004E4180. The other direction: from a bit pattern back to a number of
// steps, through the table that starts at 0x008F0D50.
//
// The highest bit that is set, counted down from bit 14, is the decade: it is
// worth -0x25A steps per place and it is taken out of the pattern. What is left
// is normalized to the same five-bit window the table is indexed by -- shifted
// up and padded with ones below bit five, shifted down above it -- and the
// table entry is added. The floor is the same -10000 an empty pattern gives.
std::optional<int> TryLookupPatternDecibels(unsigned pattern) {
#if defined(__x86_64__)
    NativeGainCurveScratch().last = -1;
#else
    *reinterpret_cast<int*>(NFS_AT(bss_0091441C)) = -1;
#endif
    if (pattern == 0) {
        return -10000;
    }

    int place = 0;
    if ((pattern & 0x4000u) == 0) {
        for (;;) {
            if (place == 0x10) {
                return -10000;
            }
            ++place;
            if ((pattern & (0x4000u >> place)) != 0) {
                break;
            }
        }
    }

    int folded = std::bit_cast<int>(pattern - (0x4000u >> place));
    int result = (-1 - place) * 0x25a;
    if (place >= 5) {
        const unsigned up = static_cast<unsigned>(place - 5);
        folded = std::bit_cast<int>((static_cast<unsigned>(folded) << up) |
                                    ((1u << up) - 1u));
    } else {
        folded >>= (5 - place);
    }

    const auto word = gainCurveStorage.InverseWord(folded);
    if (!word)
        return std::nullopt;
    result = std::bit_cast<int>(static_cast<unsigned>(result) +
                                static_cast<unsigned>(*word));
    if (result < -10000) {
        result = -10000;
    }
    return result;
}

std::optional<int> TrySampleGainCurve(unsigned shape, int x, unsigned char decibels) {
    for (;;) {
        if (shape > 9u) {
            return 0;
        }

        switch (shape) {
            // ---------------------------------------------------------------
            // The five mirrors. In decibels the mirror is a negation of the
            // shape it belongs to; in amplitude it is the shape read from the
            // far end, and the original reaches that by rewriting x and
            // falling back into the switch.
            case 1u:
            case 3u:
            case 5u:
            case 7u:
            case 9u: {
                const unsigned straight = shape - 1u;
                if (decibels != 0) {
                    const auto sample = TrySampleGainCurve(straight, x, 1);
                    if (!sample)
                        return std::nullopt;
                    return std::bit_cast<std::int32_t>(0u - static_cast<std::uint32_t>(*sample));
                }
                x = ReflectInput(x);
                shape = straight;
                continue;
            }

            // 0x004E4358. Forward walk of the table.
            case 0u: {
                const int step = x >> 6;
                const auto low = gainCurveStorage.ShapeWord(step);
                if (!low)
                    return std::nullopt;
                if (*low == 0)
                    return Publish(0, decibels);
                const auto high = gainCurveStorage.ShapeWord(step + 1);
                if (!high)
                    return std::nullopt;
                return Publish(InterpolateWord(static_cast<std::uint32_t>(*low),
                                               static_cast<std::uint32_t>(*high), x),
                               decibels);
            }

            // 0x004E43C1. The same table read from the far end and subtracted
            // from full scale, which is the shape turned upside down. No test
            // for a zero entry here.
            case 4u: {
                const int step = 0x1ff - (x >> 6);
                const auto low = gainCurveStorage.ShapeWord(step);
                const auto high = gainCurveStorage.ShapeWord(step + 1);
                if (!low || !high)
                    return std::nullopt;
                return Publish(InterpolateWord(static_cast<std::uint32_t>(ReflectInput(*low)),
                                               static_cast<std::uint32_t>(ReflectInput(*high)), x),
                               decibels);
            }

            // 0x004E438B and 0x004E4416. The squared pair. A square of an
            // amplitude is a product held in the same fifteen-bit scale; in
            // decibels it is the shape doubled, and the floor is applied
            // again because doubling can take it under.
            case 2u:
            case 6u: {
                const unsigned straight = shape == 2u ? 0u : 4u;
                const auto sample = TrySampleGainCurve(straight, x, decibels);
                if (!sample)
                    return std::nullopt;
                const auto bits = static_cast<std::uint32_t>(*sample);
                if (decibels != 0) {
                    const int doubled = std::bit_cast<std::int32_t>(bits << 1);
                    return doubled >= kFloor ? doubled : kSilence;
                }
                return std::bit_cast<std::int32_t>(bits * bits) >> 15;
            }

            // 0x004E4339. The straight line.
            default: {
                const int amplitude = ReflectInput(x);
                if (decibels == 0) {
                    return amplitude;
                }
                // Note that this one does not hold the answer above the
                // floor: the conversion's own -10000 is what comes back.
                return TryLookupPatternDecibels(
                    static_cast<unsigned>(amplitude));
            }
        }
    }
}

}  // namespace

int LookupPatternDecibels(unsigned pattern) {
    return TryLookupPatternDecibels(pattern).value_or(kSilence);
}

int SampleGainCurve(unsigned shape, int x, unsigned char decibels) {
    const auto sample = TrySampleGainCurve(shape, x, decibels);
    if (sample)
        return *sample;
    // Silence is applied after the shape operations so an invalid input can
    // never turn into positive gain in a mirrored curve.
    return decibels == 0 ? 0 : LookupPatternDecibels(0);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004e42a0, nfs::audio::SampleGainCurve);
NFS_DIAGNOSTIC_CODE(0x004e42a0, nfs::audio::SampleGainCurve);
NFS_BIND_CODE(0x004e4180, nfs::audio::LookupPatternDecibels);
NFS_DIAGNOSTIC_CODE(0x004e4180, nfs::audio::LookupPatternDecibels);
