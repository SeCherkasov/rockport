#pragma once
#include "game/math/calculation.h"

namespace nfs::camera {
using CameraNoiseWord = unsigned __attribute__((may_alias));

// Deterministic value noise used by CameraShakeRig. Each octave doubles
// frequency and halves amplitude; accumulation is rounded to binary32.
class CameraShakeNoise final {
public:
    static math::Calculation Lattice(int seed);
    static math::Calculation Interpolated(float position);
    static float Fractal(float position);
private:
#if defined(__i386__)
    static unsigned HashLattice(unsigned seed);
    static long double DecodeLattice(const volatile CameraNoiseWord& word);
    static long double FloorOperand(int truncated,
                                    const volatile CameraNoiseWord& position);
    static long double Fraction(int lattice,
                                const volatile CameraNoiseWord& position);
    static long double Blend(long double left, long double fraction,
                              unsigned rightHash, volatile CameraNoiseWord& scratch);
    static long double LatticeIncoming(volatile CameraNoiseWord* incoming);
    static long double InterpolateIncoming(volatile CameraNoiseWord* incoming);
    static float AccumulateIncoming(const volatile CameraNoiseWord* incoming);
#endif
};
} // namespace nfs::camera
