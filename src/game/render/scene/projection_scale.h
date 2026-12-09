#pragma once
#include "game/math/calculation.h"
namespace nfs::render {
// 6BE9F0: the viewport width is supplied by its real owner on native ABIs.
math::Calculation HalfWidthOverTangent(unsigned angle, int screenWidth);
} // namespace nfs::render
