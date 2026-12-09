#pragma once
#include "game/math/calculation.h"
namespace nfs::ai {
math::Calculation PotentialNosFirst(const void* base, const void* step);
math::Calculation PotentialNosSecond(const void* base, const void* step);
math::Calculation PotentialScaledPartLoad(const void* base, float value);
} // namespace nfs::ai
