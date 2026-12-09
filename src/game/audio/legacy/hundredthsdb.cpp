#include "game/audio/legacy/hundredthsdb.h"
#if defined(__i386__)
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/shared/shared_numeric_constants.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int Lookup_4e4120(int value);
}  // namespace nfs::audio

// Level conversions of the mix shapes: a level in hundredths of a decibel
// becomes a Q15 gain (0x004E4120, Lookup_4e4120 in audio/carsfxleaves.cpp)
// and, below, a float gain. The tunnel reflections (0x004BEB40) and
// 0x004B5750 use it.

namespace nfs::audio {

// 0x004E4120: cdecl, one word, bare `ret`; the Q15 gain in eax.
using Q15From4e4270Fn = int(int hundredths);

// 0x004E4270, 29 bytes. The Q15 gain of `hundredths` (0x004E4120) is loaded
// with `fild` and multiplied by the float at 0x00896AB8; the product is left
// on the x87 stack unrounded, so the answer is long double. Cdecl, bare
// `ret`.
long double GainFromHundredthsDb_4e4270(int hundredths) {
    const int q15 =
        ::nfs::Named<Q15From4e4270Fn>(&::nfs::audio::Lookup_4e4120)(hundredths);
    return static_cast<long double>(q15) *
           *reinterpret_cast<const float*>(NFS_AT(sharedSigned16NormalizationScale));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004e4270, nfs::audio::GainFromHundredthsDb_4e4270);
NFS_DIAGNOSTIC_CODE(0x004e4270, nfs::audio::GainFromHundredthsDb_4e4270);
#else
#include "game/audio/curves/gain_curve.h"
#include "game/math/precision_arithmetic.h"
namespace nfs::audio {
math::Calculation GainFromHundredthsDb_4e4270(int hundredths) {
    const int q15 = Lookup_4e4120(hundredths);
    return math::WithPrecision([&]<class Real> {
        // Original 896AB8 is binary32 0x38000100 (1/32767 rounded),
        // rather than the Q15 power-of-two scale.
        return math::IntegerFloatProduct<Real>(q15, 0x1.0002p-15f);
    });
}
}  // namespace nfs::audio
#endif
