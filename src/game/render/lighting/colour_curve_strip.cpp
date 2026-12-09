#include "game/render/lighting/colour_curve_strip.h"
#include "game/math/scalar/integer_conversion.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::math { long double BezierAt(float, const void*); }
namespace nfs::render {
namespace {
struct LockedStrip {
    int pitch;
    void* bits;
};
static_assert(sizeof(LockedStrip) == 8);
static_assert(offsetof(LockedStrip, bits) == 4);

template<class T>
volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
struct __attribute__((may_alias)) PixelWord { volatile unsigned value; };
}  // namespace

unsigned ColourCurveStrip::SampleChannel(float position, const void* curve) {
    long double value = math::BezierAt(position, curve);
    static constexpr float one = 1.0f;
    static constexpr float zero = 0.0f;
    unsigned status;
    // Native FCOM, unlike FUCOM, also raises invalid for quiet NaNs. Keep the
    // value extended, and select the clamp in C++ from its exact status masks.
    asm volatile("fcoms %[bound]\n\tfnstsw %%ax"
        : "=a"(status) : "t"(value), [bound] "m"(one) : "cc");
    if ((status & 0x0500u) != 0x0100u) {
        value = 1.0f;
    } else {
        asm volatile("fcoms %[bound]\n\tfnstsw %%ax"
            : "=a"(status) : "t"(value), [bound] "m"(zero) : "cc");
        if ((status & 0x4100u) != 0) value = 0.0f;
    }
    return static_cast<unsigned>(math::IntegerConversion::ToInt32(value * 255.0f));
}

unsigned ColourCurveStrip::SamplePixel(float position) const {
    const auto* const parameters = static_cast<const unsigned char*>(parameters_);
    const unsigned red = SampleChannel(position, parameters + 0x10);
    const unsigned green = SampleChannel(position, parameters + 0x50);
    const unsigned blue = SampleChannel(position, parameters + 0xb0);
    unsigned pixel = (red | 0xffffff00u) << 8;
    pixel = (pixel | (green & 0xffu)) << 8;
    return pixel | (blue & 0xffu);
}

long double ColourCurveStrip::NextPosition(float position) {
    long double next = static_cast<long double>(position) + 0.003921568859368563f;
    // Native computes the extended sum before the pixel store. This barrier
    // keeps that order without narrowing the sum to a binary32 temporary.
    asm volatile("" : "+t"(next) : : "memory");
    return next;
}
void ColourCurveStrip::StorePosition(volatile float& position, long double next) {
    // Native rounds to binary32 only after publishing the pixel DWORD.
    asm volatile("fstps %0" : "=m"(position) : "t"(next) : "st", "memory");
}

void* ColourCurveStrip::Fill() const {
    LockedStrip locked;
    void* const surface = Global<void*>(NFS_AT(bss_00982900));
    platform::render::MapTexture(surface, 0, &locked, ::nfs::platform::render::MapAccess::Write);
    auto* const pixels = static_cast<PixelWord*>(locked.bits);
    unsigned count = Global<unsigned>(NFS_AT(data_008F9B08));
    volatile float position = 0.0f;
    unsigned index = 0;
    if (count != 0) {
        do {
            const float sampledPosition = position;
            const unsigned pixel = SamplePixel(sampledPosition);
            const long double next = NextPosition(sampledPosition);
            pixels[index].value = pixel;
            StorePosition(position, next);
            count = Global<unsigned>(NFS_AT(data_008F9B08));
            ++index;
        } while (index < count);
    }
    // Lock and sampling callbacks may replace the shared surface or count.
    void* const again = Global<void*>(NFS_AT(bss_00982900));
    return again;
}

unsigned ColourCurveStrip::Bake() const {
    return static_cast<unsigned>(platform::render::UnlockTexture(Fill(), 0));
}

void ColourCurveStrip::BakeSubmitted() const {
    platform::render::SubmitTextureWrite(Fill(), 0);
}

unsigned __attribute__((force_align_arg_pointer)) NFS_THISCALL BakeColourCurveStripEntry(void* self) {
    return ColourCurveStrip(self).Bake();
}
}  // namespace nfs::render

NFS_BIND_CODE(0x006c3b20, nfs::render::BakeColourCurveStripEntry);
NFS_DIAGNOSTIC_CODE(0x006c3b20, nfs::render::BakeColourCurveStripEntry);
