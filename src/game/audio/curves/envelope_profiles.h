#pragma once

#include <cstdint>

#include "game/audio/curves/range_curve.h"

namespace nfs::audio {

struct EnvelopePoint {
    float time;
    std::int32_t first;
    std::int32_t second;
};
static_assert(sizeof(EnvelopePoint) == 12);

struct EnvelopeProfile {
    const EnvelopePoint* points;
    int intervalCount;
};

// The selector is the effect ID minus six; unsupported IDs use the default.
EnvelopeProfile SelectEnvelopeProfile(unsigned selector);
RangeCurve& EngineRedlineCurve();

}  // namespace nfs::audio
