#pragma once

#include "core/original_data/copy.h"

namespace nfs::math {

// Positive magnitudes; callers keep the native order and signs of operations.
struct YiqToRgbCoefficients {
    NfsDouble blueQ;
    NfsDouble blueI;
    NfsDouble greenQ;
    NfsDouble greenI;
    NfsDouble redQ;
    NfsDouble redI;
};
static_assert(sizeof(YiqToRgbCoefficients) == 0x30);
static_assert(alignof(YiqToRgbCoefficients) == 4);
extern const YiqToRgbCoefficients yiqToRgbCoefficients __asm__("yiqToRgbCoefficients");

}  // namespace nfs::math
