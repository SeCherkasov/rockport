#if defined(__x86_64__)
#include "game/math/scalar/power.h"
namespace nfs::math {
void Raise_627210(void* self, float* value) {
    const float exponent = *reinterpret_cast<const float*>(static_cast<unsigned char*>(self) + 0x28);
    const Calculation base = *value;
    *value = static_cast<float>(base < 0.0 ? -Power(-base, exponent) : Power(base, exponent));
}
}
#else
#include "game/math/scalar/power.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"

namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00627210, 56 bytes. Raise the float at `value` to the power held at
// +0x28 of the object, keeping the sign: a value below zero (0x00890968 is
// 0.0f; mask 0x5 with jp at 0x00627222, so unordered takes the plain path)
// is negated, raised and negated back (0x00627224..0x00627235); otherwise it
// is raised as it is (0x00627238..0x00627245). Both call _CIpow (0x007C45F0)
// with the base in st(1) and the exponent in st(0), and store the wide
// answer with one fstp DWORD. No reference to the body in the image. A
// candidate for `make diff`. Thiscall, one stack word, `ret 4`.
void NFS_THISCALL Raise_627210(void* self, float* value) {
    const float exponent = At<float>(self, 0x28);
    if (*value < 0.0f) {
        const long double base = -static_cast<long double>(*value);
        *value = static_cast<float>(
            -::nfs::math::Power(base, exponent));
        return;
    }
    *value = static_cast<float>(::nfs::math::Power(*value, exponent));
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00627210, nfs::math::Raise_627210);
NFS_DIAGNOSTIC_CODE(0x00627210, nfs::math::Raise_627210);

#endif
