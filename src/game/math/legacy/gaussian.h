#pragma once

#include "game/math/calculation.h"

namespace nfs::math {
// The polar sampler carries a stored binary32 deviate and a one-byte flag.
// The caller owns both state cells and supplies the existing 15-bit generator.
Calculation GaussianSample(float& saved, unsigned char& available, int (*next)());
Calculation GaussianJitter(float value, float spread, Calculation deviate);
} // namespace nfs::math

namespace nfs::ai {
math::Calculation Gaussian_6e9020();
}
