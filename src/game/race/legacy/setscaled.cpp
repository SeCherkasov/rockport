#include "game/math/scalar/integer_conversion.h"
#include "game/race/parameters/packed_race_number.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
}  // namespace nfs::frontend

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// SetScaled, zGameplay.obj.

namespace nfs::race {
namespace {


}  // namespace

// 0x00527D40, FixedPoint::GetScale: cdecl, no arguments.
using Scale5ea470Fn = unsigned ();

// 0x005EA470, 36 bytes. Stores into the sixteen-bit word at `self` the
// value times the fixed-point scale, truncated by _ftol from the wide
// product (`fild`, `fmul DWORD`), and answers `self`. Thiscall, `ret 0x4`.
void* NFS_THISCALL SetScaled_5ea470(void* self, float value) {
    const int scale = ::nfs::race::PackedRaceNumber::RatioScale();
    const math::Calculation product = math::WithPrecision([&]<class Real>() -> math::Calculation {
        // FILD32 is exact even in PC24; round after the multiplication.
        return static_cast<Real>(static_cast<math::Calculation>(scale) * value);
    });
    *static_cast<unsigned short*>(self) =
        static_cast<unsigned short>(::nfs::math::IntegerConversion::ToInt32(product));
    return self;
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005ea470, nfs::race::SetScaled_5ea470);
NFS_DIAGNOSTIC_CODE(0x005ea470, nfs::race::SetScaled_5ea470);
