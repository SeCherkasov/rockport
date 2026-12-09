#pragma once
#include "game/math/calculation.h"
namespace nfs::audio {
// Borrowed resource tables: at least 13 semitone and 100 cent entries.
struct PitchCurveTables {
    const float* semitoneRatio;
    const float* centRatio;
};
math::Calculation PitchRatio(int steps, const PitchCurveTables&);
int PitchMultiplier(unsigned packedCents, const PitchCurveTables&);
// The named mixer entry uses the tables published by the audio resource owner.
void BindPitchCurveTables(const PitchCurveTables&);
const PitchCurveTables& CurrentPitchCurveTables();
}
