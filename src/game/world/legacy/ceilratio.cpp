#include "game/net/legacy/bitstream_units.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// CeilRatio, zWorld.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline long double Wide732e00(float value) { return value; }
constexpr auto kOne732e00 = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);   // 1.0f


// A wide quotient truncated, then raised by one when the truncation fell
// below its float rounding. The original keeps the quotient wide for the
// first _ftol and compares against the `fst` slot: `fcom` of the truncated
// integer against the slot, mask 0x5 with `jp` past the `fadd`, so only
// "less" adds one -- equal, greater and unordered keep it.
int CeilOfRatio732e00(long double quotient) {
    volatile float slot = static_cast<float>(quotient);
    const float rounded = slot;
    long double value = ::nfs::math::IntegerConversion::ToInt32(quotient);
    if (value < Wide732e00(rounded)) {
        value += Global<const float>(NFS_LOCATION_ADDRESS(kOne732e00));
    }
    return ::nfs::math::IntegerConversion::ToInt32(value);
}

}  // namespace

// 0x00732E00, 55 bytes. The word at +0x400 over the int at 0x008B5E88,
// rounded up to an integer. thiscall, bare `ret` (the last _ftol is a tail
// jump and its eax is the answer).
int NFS_THISCALL CeilRatio_732e00(void* self) {
    const long double quotient =
        static_cast<long double>(At<int>(self, 0x400u)) /
        static_cast<long double>(Global<const int>(NFS_AT(bitsPerStreamByte)));
    return CeilOfRatio732e00(quotient);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00732e00, nfs::world::CeilRatio_732e00);
NFS_DIAGNOSTIC_CODE(0x00732e00, nfs::world::CeilRatio_732e00);
