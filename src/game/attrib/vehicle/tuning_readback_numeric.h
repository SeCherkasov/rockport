#pragma once
#include "game/math/calculation.h"
namespace nfs::attrib {
// Borrowed attribute/cursor and registry owners. Replies are raw words;
// division, weighting, correction and interpolation stay in the numerical body.
struct TuningReadbackSource {
    virtual ~TuningReadbackSource() = default;
    virtual bool Bounds(void* handle, bool upper, unsigned* triple) = 0;
    virtual int MaximumLevel(void* handle, int slot) = 0;
    virtual unsigned Level(void* handle, unsigned slot) = 0;
    virtual unsigned InstalledFlags(void* handle) = 0;
};
struct TuningReadbackData {
    const volatile float (*weights)[3];
    const volatile float& zero;
    const volatile float& one;
    const volatile float& epsilon;
    const volatile float& correction;
};
math::Calculation ReadUpgradeFraction(TuningReadbackSource&, void*, int,
                                      const TuningReadbackData&);
bool BlendTuningReadback(TuningReadbackSource&, void*, volatile float*,
                        const TuningReadbackData&);
} // namespace nfs::attrib
