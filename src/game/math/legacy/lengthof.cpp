#if defined(__x86_64__)
#include "game/math/legacy/lengthof.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/precision_arithmetic.h"
#include <cstring>
namespace nfs::math {
void CrossProduct_444dc0(const float* a, const float* b, float* out) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> void {
        // 0x00444DC0 reads every input before publishing XYZ; W is a raw word.
        const Real ax = a[0], ay = a[1], az = a[2];
        const Real bx = b[0], by = b[1], bz = b[2];
        const float x = static_cast<float>(ay * bz - az * by);
        const float y = static_cast<float>(az * bx - ax * bz);
        const float z = static_cast<float>(ax * by - ay * bx);
        out[0] = x;
        out[1] = y;
        out[2] = z;
    });
}
Calculation LengthOf_410180(const float* vector) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> Calculation {
        const Calculation x = vector[0], y = vector[1], z = vector[2];
        auto round = [](Calculation value) { return RoundCalculation<Real>(value); };
        // PC24 rounds the significand of each x87 operation, but keeps its
        // exponent until the single FST32 sum at 41019C. In particular three
        // 2^-75 components must not underflow as three separate float products.
        const float square = StoreCalculation32(
            round(round(round(x * x) + round(y * y)) + round(z * z)));
        return SquareRootRaw(square);
    });
}
float Clamp_401d70(float value, float low, float high) {
    const float capped = value < high ? value : high;
    const volatile Calculation selected = low > capped ? low : capped;
    return static_cast<float>(selected);
}
Calculation RandomScaledFrom_45d9e0(float scale, unsigned* state) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> Calculation {
        const unsigned old = *state;
        const unsigned c = old ^ 0x1d872b41u;
        const unsigned t = c ^ (c >> 5);
        *state = (t << 27) ^ t ^ c;
        // The signed-negative correction cannot be reached after this modulus.
        const int remainder = static_cast<int>(old % 0x7fffffffu);
        const Calculation scaled = IntegerFloatProduct<Real>(remainder, scale);
        return RoundCalculation<Real>(scaled * Calculation{0x1p-31f});
    });
}
}
#else
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/lengthof.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {

// --------------------------------------------------------------- math ----


namespace batch14detail {

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

}  // namespace batch14detail

// 0x00444DC0. The cross product of the first argument by the second into the
// third, component by component through the x87 stack. Every component of
// both inputs is read before the first store lands, which is what makes a
// call with destination == either input safe; the ordered block keeps that.
// The fourth word of the destination is read out and written back unchanged
// -- the original opens a scratch slot for it before it stores anything.
void CrossProduct_444dc0([[maybe_unused]] const float* a,
                          [[maybe_unused]] const float* b,
                          [[maybe_unused]] float* out) {
    // Round XYZ in the original private words, then publish raw result
    // words and restore W without any floating-point conversion.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "sub esp,0x10\n\t"
        "mov ecx,DWORD PTR [esp+0x18]\n\t"
        "fld DWORD PTR [ecx+0x8]\n\t"
        "mov eax,DWORD PTR [esp+0x14]\n\t"
        "fmul DWORD PTR [eax+0x4]\n\t"
        "fld DWORD PTR [ecx+0x4]\n\t"
        "fmul DWORD PTR [eax+0x8]\n\t"
        "fsubp st(1),st\n\t"
        "fstp DWORD PTR [esp]\n\t"
        "mov edx,DWORD PTR [esp]\n\t"
        "fld DWORD PTR [ecx]\n\t"
        "fmul DWORD PTR [eax+0x8]\n\t"
        "fld DWORD PTR [eax]\n\t"
        "fmul DWORD PTR [ecx+0x8]\n\t"
        "fsubp st(1),st\n\t"
        "fstp DWORD PTR [esp+0x4]\n\t"
        "fld DWORD PTR [eax]\n\t"
        "fmul DWORD PTR [ecx+0x4]\n\t"
        "fld DWORD PTR [ecx]\n\t"
        "fmul DWORD PTR [eax+0x4]\n\t"
        "mov eax,DWORD PTR [esp+0x1c]\n\t"
        "mov ecx,DWORD PTR [eax+0xc]\n\t"
        "fsubp st(1),st\n\t"
        "mov DWORD PTR [esp+0xc],ecx\n\t"
        "mov ecx,DWORD PTR [esp+0x4]\n\t"
        "mov DWORD PTR [eax],edx\n\t"
        "fstp DWORD PTR [esp+0x8]\n\t"
        "mov edx,DWORD PTR [esp+0x8]\n\t"
        "mov DWORD PTR [eax+0x4],ecx\n\t"
        "mov ecx,DWORD PTR [esp+0xc]\n\t"
        "mov DWORD PTR [eax+0x8],edx\n\t"
        "mov DWORD PTR [eax+0xc],ecx\n\t"
        "add esp,0x10\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x00410180. The length of a three-vector. The sum of squares runs on the
// x87 stack and is NARROWED TO FLOAT before the root -- the original spills
// it over its own argument slot and tail-jumps into the square root at
// 0x005C5E80, which reads a float from there. That root is ours already
// (rawmath.cpp), so it is called by name: an OriginalAt onto a replaced
// address would come back to our own hook.
long double LengthOf_410180(const float* v) {
    // The sum overwrites this function's actual incoming pointer word before
    // the source words drain. All four registered originals have this order.
    asm volatile(
        "movl %[formal], %%eax\n\t"
        "flds 8(%%eax)\n\t"
        "flds 4(%%eax)\n\t"
        "flds 0(%%eax)\n\t"
        "fld %%st(0)\n\t"
        "fmul %%st(1), %%st\n\t"
        "fld %%st(2)\n\t"
        "fmul %%st(3), %%st\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fld %%st(3)\n\t"
        "fmul %%st(4), %%st\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fstps %[formal]\n\t"
        "movl %[formal], %%eax\n\t"
        "fstp %%st(0)\n\t"
        "movl %%eax, %[formal]\n\t"
        "fstp %%st(0)\n\t"
        "fstp %%st(0)\n\t"
        "jmp " NFS_ASM_CODE(6053504)
        : [formal] "+m"(v)
        :
        : "eax", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)");
    // The root inherits this exact return address and the rewritten argument.
    // A typed call compiled as CALL/RET creates a different outgoing frame.
    __builtin_unreachable();
}

// 0x00401D70. Compare physical argument words in the original x87 order.
__attribute__((naked)) float Clamp_401d70(float value, float low, float high) {
    asm(
        ".intel_syntax noprefix\n\t"
        "fld DWORD PTR [esp+4]\n\t"
        "fcomp DWORD PTR [esp+12]\n\t"
        "fnstsw ax\n\t"
        "test ah,5\n\t"
        "jp 1f\n\t"
        "fld DWORD PTR [esp+4]\n\t"
        "jmp 2f\n\t"
        "1: fld DWORD PTR [esp+12]\n\t"
        "2: fld DWORD PTR [esp+8]\n\t"
        "fcomp st(1)\n\t"
        "fnstsw ax\n\t"
        "test ah,0x41\n\t"
        "jne 3f\n\t"
        "fstp st(0)\n\t"
        "fld DWORD PTR [esp+8]\n\t"
        "3: ret\n\t"
        ".att_syntax prefix\n\t");
}

// 0x0045D9E0. The scaled generator again, but over a state word the caller
// hands in instead of the one at 0x008EC4E0. Same recurrence, same dead
// branch on the sign of the remainder, same order of multiplies. The scale
// is the first argument and the state pointer the second.
long double RandomScaledFrom_45d9e0(float scale, unsigned* state) {
    const unsigned old = *state;
    const unsigned c = old ^ 0x1d872b41u;
    const unsigned t = c ^ (c >> 5);
    *state = (t << 27) ^ t ^ c;
    const int remainder = static_cast<int>(old % 0x7fffffffu);
    long double value = static_cast<long double>(remainder);
    if (remainder < 0) {
        value += static_cast<long double>(
            batch14detail::Constant(NFS_AT_INT(sharedUnsigned32WrapFloat)));
    }
    value *= static_cast<long double>(scale);
    value *= static_cast<long double>(
        batch14detail::Constant(NFS_AT_INT(rdata_00894158)));
    return value;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00444dc0, nfs::math::CrossProduct_444dc0);
NFS_DIAGNOSTIC_CODE(0x00444dc0, nfs::math::CrossProduct_444dc0);
NFS_BIND_CODE(0x00410180, nfs::math::LengthOf_410180);
NFS_DIAGNOSTIC_CODE(0x00410180, nfs::math::LengthOf_410180);
NFS_BIND_CODE(0x00401d70, nfs::math::Clamp_401d70);
NFS_DIAGNOSTIC_CODE(0x00401d70, nfs::math::Clamp_401d70);
NFS_BIND_CODE(0x0045d9e0, nfs::math::RandomScaledFrom_45d9e0);
NFS_DIAGNOSTIC_CODE(0x0045d9e0, nfs::math::RandomScaledFrom_45d9e0);
NFS_BIND_CODE(0x00444e40, nfs::math::CrossProduct_444dc0);
NFS_DIAGNOSTIC_CODE(0x00444e40, nfs::math::CrossProduct_444dc0);

// Batch 19. More copies of the body just above, found by the instruction
// skeleton rather than by the bytes: the call displacements differ with the
// address, which is why `make twins` did not group them.
NFS_BIND_CODE(0x00410000, nfs::math::LengthOf_410180);
NFS_DIAGNOSTIC_CODE(0x00410000, nfs::math::LengthOf_410180);
NFS_BIND_CODE(0x00488530, nfs::math::LengthOf_410180);
NFS_DIAGNOSTIC_CODE(0x00488530, nfs::math::LengthOf_410180);
NFS_BIND_CODE(0x00488570, nfs::math::LengthOf_410180);
NFS_DIAGNOSTIC_CODE(0x00488570, nfs::math::LengthOf_410180);

#endif
