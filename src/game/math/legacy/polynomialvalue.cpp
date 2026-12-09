#if defined(__x86_64__)
#include "game/math/calculation.h"
namespace nfs::math {
template <unsigned Count>
void PolynomialValue(void* self, float* result, float t) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> void {
        static_assert(Count == 3u);
        auto* const bytes = static_cast<unsigned char*>(self);
        for (unsigned row = 0; row != Count; ++row) {
            const float* coefficients = reinterpret_cast<const float*>(bytes + 0x10 + row * 0x2c);
            // 0x0046C230: each row rounds once at its own output store.
            const Real value =
                ((static_cast<Real>(t) * coefficients[0] + coefficients[1]) * t +
                 coefficients[2]) * t + coefficients[3];
            result[row] = static_cast<float>(value);
        }
    });
}
template void PolynomialValue<3u>(void*, float*, float);
}
#else
#include "core/hook.h"
#include "core/original.h"

// PolynomialValue, zCamera.obj.

namespace nfs::math {

// 0x0046C230: three Horner rows, each kept wide until its DWORD store.
// Formal time is reread at every original use, including after output stores.
template <unsigned Count>
void NFS_THISCALL PolynomialValue(void* self, float* result, float t) {
    static_assert(Count == 3u);
    [[maybe_unused]] float* resultRegister;
    asm volatile(
        "flds %[time]\n\t"
        "movl %[result], %%eax\n\t"
        "fmuls 0x10(%%ecx)\n\t"
        "fadds 0x14(%%ecx)\n\t"
        "fmuls %[time]\n\t"
        "fadds 0x18(%%ecx)\n\t"
        "fmuls %[time]\n\t"
        "fadds 0x1c(%%ecx)\n\t"
        "fstps (%%eax)\n\t"
        "flds %[time]\n\t"
        "fmuls 0x3c(%%ecx)\n\t"
        "fadds 0x40(%%ecx)\n\t"
        "fmuls %[time]\n\t"
        "fadds 0x44(%%ecx)\n\t"
        "fmuls %[time]\n\t"
        "fadds 0x48(%%ecx)\n\t"
        "fstps 0x4(%%eax)\n\t"
        "flds %[time]\n\t"
        "fmuls 0x68(%%ecx)\n\t"
        "fadds 0x6c(%%ecx)\n\t"
        "fmuls %[time]\n\t"
        "fadds 0x70(%%ecx)\n\t"
        "fmuls %[time]\n\t"
        "fadds 0x74(%%ecx)\n\t"
        "fstps 0x8(%%eax)"
        : "=&a"(resultRegister)
        : "c"(self), [result] "m"(result), [time] "m"(t)
        : "memory", "st");
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0046c230, nfs::math::PolynomialValue<3u>);
NFS_DIAGNOSTIC_CODE(0x0046c230, nfs::math::PolynomialValue<3u>);

#endif
