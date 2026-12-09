#if defined(__x86_64__)
#include "game/audio/vehicle/pitch_curve.h"
namespace nfs::audio {
int PitchMultiplier_4ea620(unsigned cents) { return PitchMultiplier(cents, CurrentPitchCurveTables()); }
}
#else
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
long double Curve_4e4060(int steps);
}  // namespace nfs::audio



// NFSMixShape, zEAXSound2.obj.

namespace nfs::audio {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


}  // namespace

// 0x004EA620, 33 bytes. NFSMixShape::GetIntPitchMultFromCents: the word,
// sign-extended from sixteen bits only when bit 15 is set, through the
// curve 0x004E4060 (cdecl, st(0)), times the float at 0x00899088, wide,
// truncated by _ftol (reached by a tail jump). cdecl, bare `ret`.
using Curve4ea620Fn = long double(int steps);

int PitchMultiplier_4ea620(unsigned cents) {
    if ((cents & 0x8000u) != 0u) {
        cents |= 0xffff0000u;
    }
    const long double product =
        ::nfs::Named<Curve4ea620Fn>(&::nfs::audio::Curve_4e4060)(static_cast<int>(cents)) *
        Global<const float>(NFS_AT(rdata_00899088));
    return ::nfs::math::IntegerConversion::ToInt32(product);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004ea620, nfs::audio::PitchMultiplier_4ea620);
NFS_DIAGNOSTIC_CODE(0x004ea620, nfs::audio::PitchMultiplier_4ea620);

#endif
