#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/math/scalar/fixed_point16_scale.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
unsigned AnyPending_78eba0();
}  // namespace nfs::net
namespace nfs::world {
long double Phase_73c980();
}  // namespace nfs::world



// Fade, zWorld.obj.

namespace nfs::world {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline long double Wide732e00(float value) { return value; }

constexpr auto kZero732e00 = NFS_DATA_LOCATION(sharedFloatZero);  // 0.0f
constexpr auto kOne732e00 = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);   // 1.0f


// The shared head of 0x0073C9F0 and 0x0073CA50: the phase, scaled and
// mixed with the caller's float, becomes a packed angle. 0x0073C980 answers
// wide in st(0); the product with 0x008AB698 and the sum stay wide, and the
// last multiply by 0x00893348 goes straight into _ftol. The quotient by 360
// is the signed magic-number division (0xB60B60B7) and truncates toward
// zero.
using Phase73c9f0Fn = long double();

int PackedAngle73c9f0(float mix) {
    const long double phase = ::nfs::Named<Phase73c9f0Fn>(&::nfs::world::Phase_73c980)();
    const long double sum = phase * Global<const float>(NFS_AT(rdata_008AB698)) +
                            Wide732e00(mix) *
                                Global<const float>(NFS_AT(sharedFloat0p02));
    return ::nfs::math::IntegerConversion::ToInt32(sum * Global<const float>(::nfs::math::FixedPoint16ScaleAddress())) /
           360;
}

// bSin (0x0045DB30) and bCos (0x0045DBF0) are cdecl with one pushed word
// and answer wide in st(0).
using PackedTrig73c9f0Fn = long double(int angle);

}  // namespace

// 0x0073C9F0, 94 bytes. One minus the magnitude of the cosine of the mixed
// phase, the cosine clamped at zero from below: `fcom` against 0.0f, mask
// 0x5 with `jp` past the replacement, so only "less" becomes zero. Wide
// answer (`fsubr` then `ret`). cdecl, bare `ret`; the caller pushes a second
// word that is never read.
long double Fade_73c9f0(float mix, [[maybe_unused]] unsigned unused) {
    long double wave = ::nfs::CodeAt<PackedTrig73c9f0Fn>(0x0045dbf0u)(
        PackedAngle73c9f0(mix));
    if (wave < Global<const float>(NFS_LOCATION_ADDRESS(kZero732e00))) {
        wave = Global<const float>(NFS_LOCATION_ADDRESS(kZero732e00));
    }
    return Global<const float>(NFS_LOCATION_ADDRESS(kOne732e00)) - __builtin_fabsl(wave);
}

}  // namespace nfs::world

namespace nfs::world {
namespace {// 0x0078EBA0 answers in al.
using AnyPending73ca50Fn = unsigned();

}  // namespace

// 0x0073CA50, 120 bytes. One minus the magnitude of the sine of the mixed
// phase. The sine is rounded into the argument slot (`fst` at 0x0073CA90)
// and the wide value compared against 0.0f: mask 0x5 with `jp` keeps the
// slot on "greater, equal or unordered". On "less" the slot becomes zero
// only when the byte at 0x009B0FB9 is clear and 0x0078EBA0 answers zero.
// The magnitude is taken of the reloaded slot. cdecl, bare `ret`; wide
// answer, second pushed word unread.
long double Fade_73ca50(float mix, [[maybe_unused]] unsigned unused) {
    const long double wave = ::nfs::CodeAt<PackedTrig73c9f0Fn>(0x0045db30u)(
        PackedAngle73c9f0(mix));
    volatile float slot = static_cast<float>(wave);
    if (wave < Global<const float>(NFS_LOCATION_ADDRESS(kZero732e00)) &&
        NFS_OBJ(onlineManagerStorage, .field_19) == 0 &&
        (::nfs::Named<AnyPending73ca50Fn>(&::nfs::net::AnyPending_78eba0)() & 0xffu) == 0) {
        slot = 0.0f;
    }
    return Global<const float>(NFS_LOCATION_ADDRESS(kOne732e00)) -
           __builtin_fabsl(Wide732e00(slot));
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0073c9f0, nfs::world::Fade_73c9f0);
NFS_DIAGNOSTIC_CODE(0x0073c9f0, nfs::world::Fade_73c9f0);
NFS_BIND_CODE(0x0073ca50, nfs::world::Fade_73ca50);
NFS_DIAGNOSTIC_CODE(0x0073ca50, nfs::world::Fade_73ca50);
