#pragma once
#include "game/math/calculation.h"
namespace nfs::math {
Calculation SnapGrid(int count, float scale);
int SnappedGridCount(int count, float scale);
} // namespace nfs::math
