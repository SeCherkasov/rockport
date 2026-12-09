#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>

#include "game/audio/vehicle/road_noise_speed_knots.h"

namespace nfs::audio {

struct GainCurveTables {
    float voiceSmoothing;
    std::int32_t forwardGain[603];
    std::int32_t inverseGain[512];
    std::int32_t shape[513];
    float semitoneRatio[13];
    float centRatio[103];
};

static_assert(offsetof(GainCurveTables, forwardGain) == 0x4);
static_assert(offsetof(GainCurveTables, inverseGain) == 0x970);
static_assert(offsetof(GainCurveTables, shape) == 0x1170);
static_assert(offsetof(GainCurveTables, semitoneRatio) == 0x1974);
static_assert(offsetof(GainCurveTables, centRatio) == 0x19a8);
static_assert(sizeof(GainCurveTables) == 0x1b44);

struct GainCurveStorage {
    GainCurveTables tables;
    RoadNoiseSpeedKnots roadNoiseSpeed;

    std::optional<int> InverseWord(int index) const {
        return ReadRelativeWord(offsetof(GainCurveTables, inverseGain), index);
    }

    std::optional<int> ShapeWord(int index) const {
        return ReadRelativeWord(offsetof(GainCurveTables, shape), index);
    }

private:
    std::optional<int> ReadRelativeWord(std::size_t base, int index) const {
        // Keep the original 32-bit address arithmetic and access to other
        // words in this bank. Unrelated linked data is not part of the bank.
        const auto offset = static_cast<std::uint32_t>(base) +
                            static_cast<std::uint32_t>(index) * 4u;
        std::int32_t word;
        if (offset > sizeof(*this) - sizeof(word))
            return std::nullopt;
        const auto* bytes = reinterpret_cast<const unsigned char*>(this);
        std::memcpy(&word, bytes + offset, sizeof(word));
        return word;
    }
};

static_assert(offsetof(GainCurveStorage, tables) == 0);
static_assert(offsetof(GainCurveStorage, roadNoiseSpeed) == 0x1b44);
static_assert(sizeof(GainCurveStorage) == 0x1b7c);

extern constinit GainCurveStorage gainCurveStorage __asm__("gainCurveStorage");

}  // namespace nfs::audio
