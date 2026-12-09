#include "game/race/status/post_race_rating_runtime.h"
#include "game/math/scalar/integer_conversion.h"

#if !defined(__x86_64__)
#include "core/hook.h"
#include "core/original.h"
#endif

namespace nfs::race {

// 0x005DB470 maps unordered and <= -1 to -1, then caps at +1. Preserve
// PC24/53 multiplication before truncating the signed sixteen-bit fraction.
unsigned short EncodeRatingFraction(float value) {
    const float chosen = !(value > -1.0f) ? -1.0f : value > 1.0f ? 1.0f : value;
    return math::WithPrecision([&]<class Real>() -> unsigned short {
        const Real scaled = Real{chosen} * Real{32767.0f};
        return static_cast<unsigned short>(math::IntegerConversion::ToInt32(scaled));
    });
}

#if !defined(__x86_64__)
void NFS_THISCALL SetFraction_5db470(void* self, float value) {
    *reinterpret_cast<unsigned short*>(static_cast<unsigned char*>(self) + 0x10) =
        EncodeRatingFraction(value);
}
#endif
} // namespace nfs::race

#if !defined(__x86_64__)
NFS_BIND_CODE(0x005db470, nfs::race::SetFraction_5db470);
NFS_DIAGNOSTIC_CODE(0x005db470, nfs::race::SetFraction_5db470);
#endif
