#include "game/math/geometry/legacy_geometry.h"
#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/math/original_data/objects.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// The twenty-fourth slice of the band.
//
// The first one here is the turn-a-vector routine with a place added on the
// end. It writes each component twice: once with the turned value and once with
// the place added, and the second write reads the place back out of memory. If
// the caller hands in the same block for the place and for the answer — and
// nothing stops it — the second read sees the first write. Both writes are
// therefore kept. Its inner product is gathered in a different order from the
// copy in geom22, so the two are not shared.
//
// The turn about an axis here is the four-by-four form of the one in geom23:
// the same nine cells, plus a one in the corner and a nought in the rest of the
// fourth row and column.
//
// The crossing test works in the ground plane and compares both parameters
// against a tenth of a thousandth on either side, which lets a crossing that
// falls a hair outside a segment still count. The two ways round — a positive
// and a negative denominator — are spelled out separately because that is how
// the original tests them, and the second parameter is never rounded to a float
// where the first is.

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double SquareRoot(long double value) {
    long double result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

inline long double Cosine(long double value) {
    long double result;
    __asm__("fcos" : "=t"(result) : "0"(value));
    return result;
}

inline long double Sine(long double value) {
    long double result;
    __asm__("fsin" : "=t"(result) : "0"(value));
    return result;
}

inline long double Wide(float value) { return value; }

// One `fst`/`fstp` of the original into four bytes. A `const float` name is
// not a narrowing at -O3 when the expression is already made of floats, and a
// cast is not one either; the volatile slot is.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

}  // namespace

// A vector turned by a four-component turn and then moved by a place. The three
// turned components are written out first and the moved ones over the top of
// them; only the leading one goes back through a float on the way, the other
// two are still on the stack when the place is added.


// A turn of a given angle about a given axis written as a full four-by-four.
// The angle arrives in degrees and an axis of any length is brought to one on
// the way; an angle that scales to exactly nought lays down the plain one.


// Whether two segments cross in the ground plane, each given as two points
// sixteen bytes apart with the first and third components taken. Parallel
// segments — a denominator of exactly nought — never cross. When a place is
// given for the answer it is filled in with the crossing, its middle component
// carried along from the first segment and its fourth set to one.
bool IntersectSegmentsXZ([[maybe_unused]] const void* first,
                         [[maybe_unused]] const void* second,
                         [[maybe_unused]] void* result) {
    // 0x00767280: keep raw snapshots, the two true argument-slot scratch
    // writes, and the original x87/status sequence (peak three, net zero).
    // AL is the answer; the remaining physical volatile replies are retained.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "sub esp,0x20\n\t"
        "mov ecx,DWORD PTR [esp+0x24]\n\t"
        "mov eax,DWORD PTR [ecx]\n\t"
        "fld DWORD PTR [ecx+0x10]\n\t"
        "mov edx,DWORD PTR [ecx+0x8]\n\t"
        "mov DWORD PTR [esp+0x4],eax\n\t"
        "fsub DWORD PTR [esp+0x4]\n\t"
        "mov eax,DWORD PTR [esp+0x28]\n\t"
        "mov DWORD PTR [esp+0xc],edx\n\t"
        "mov edx,DWORD PTR [eax]\n\t"
        "fstp DWORD PTR [esp]\n\t"
        "mov DWORD PTR [esp+0x28],edx\n\t"
        "fld DWORD PTR [ecx+0x18]\n\t"
        "fsub DWORD PTR [esp+0xc]\n\t"
        "fstp DWORD PTR [esp+0x8]\n\t"
        "fld DWORD PTR [eax+0x8]\n\t"
        "fld DWORD PTR [eax+0x10]\n\t"
        "fsub DWORD PTR [esp+0x28]\n\t"
        "fstp DWORD PTR [esp+0x10]\n\t"
        "fld DWORD PTR [eax+0x18]\n\t"
        "fsub st,st(1)\n\t"
        "fst DWORD PTR [esp+0x14]\n\t"
        "fmul DWORD PTR [esp]\n\t"
        "fld DWORD PTR [esp+0x10]\n\t"
        "fmul DWORD PTR [esp+0x8]\n\t"
        "fsubp st(1),st\n\t"
        "fstp DWORD PTR [esp+0x24]\n\t"
        "fld DWORD PTR [" NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "]\n\t"
        "fld DWORD PTR [esp+0x24]\n\t"
        "fucompp\n\t"
        "fnstsw ax\n\t"
        "test ah,0x44\n\t"
        "jnp .L767280_7673ea_%=\n\t"
        "fld DWORD PTR [esp+0xc]\n\t"
        "fsub st,st(1)\n\t"
        "fstp DWORD PTR [esp+0x18]\n\t"
        "fstp st(0)\n\t"
        "fld DWORD PTR [esp+0x4]\n\t"
        "fsub DWORD PTR [esp+0x28]\n\t"
        "fstp DWORD PTR [esp+0x1c]\n\t"
        "fld DWORD PTR [esp+0x18]\n\t"
        "fmul DWORD PTR [esp+0x10]\n\t"
        "fld DWORD PTR [esp+0x1c]\n\t"
        "fmul DWORD PTR [esp+0x14]\n\t"
        "fsubp st(1),st\n\t"
        "fst DWORD PTR [esp+0x28]\n\t"
        "fcomp DWORD PTR [" NFS_ASM_AT(geometryNegativeTolerance, +0x0, 0x008a355c) "]\n\t"
        "fnstsw ax\n\t"
        "test ah,0x1\n\t"
        "jne .L767280_76733c_%=\n\t"
        "fld DWORD PTR [esp+0x28]\n\t"
        "fcomp DWORD PTR [esp+0x24]\n\t"
        "fnstsw ax\n\t"
        "test ah,0x41\n\t"
        "jnp .L767280_767364_%=\n\t"
        ".L767280_76733c_%=:\n\t"
        "fld DWORD PTR [esp+0x28]\n\t"
        "fcomp DWORD PTR [" NFS_ASM_AT(sharedGeometryEpsilon, +0x0, 0x00891218) "]\n\t"
        "fnstsw ax\n\t"
        "test ah,0x41\n\t"
        "jp .L767280_7673ec_%=\n\t"
        "fld DWORD PTR [esp+0x28]\n\t"
        "fcomp DWORD PTR [esp+0x24]\n\t"
        "fnstsw ax\n\t"
        "test ah,0x1\n\t"
        "jne .L767280_7673ec_%=\n\t"
        ".L767280_767364_%=:\n\t"
        "fld DWORD PTR [esp+0x18]\n\t"
        "fmul DWORD PTR [esp]\n\t"
        "fld DWORD PTR [esp+0x1c]\n\t"
        "fmul DWORD PTR [esp+0x8]\n\t"
        "fsubp st(1),st\n\t"
        "fcom DWORD PTR [" NFS_ASM_AT(geometryNegativeTolerance, +0x0, 0x008a355c) "]\n\t"
        "fnstsw ax\n\t"
        "test ah,0x1\n\t"
        "jne .L767280_76738d_%=\n\t"
        "fcom DWORD PTR [esp+0x24]\n\t"
        "fnstsw ax\n\t"
        "test ah,0x41\n\t"
        "jnp .L767280_7673a7_%=\n\t"
        ".L767280_76738d_%=:\n\t"
        "fcom DWORD PTR [" NFS_ASM_AT(sharedGeometryEpsilon, +0x0, 0x00891218) "]\n\t"
        "fnstsw ax\n\t"
        "test ah,0x41\n\t"
        "jp .L767280_7673ea_%=\n\t"
        "fcomp DWORD PTR [esp+0x24]\n\t"
        "fnstsw ax\n\t"
        "test ah,0x1\n\t"
        "jne .L767280_7673ec_%=\n\t"
        "jmp .L767280_7673a9_%=\n\t"
        ".L767280_7673a7_%=:\n\t"
        "fstp st(0)\n\t"
        ".L767280_7673a9_%=:\n\t"
        "mov eax,DWORD PTR [esp+0x2c]\n\t"
        "test eax,eax\n\t"
        "je .L767280_7673e4_%=\n\t"
        "fld DWORD PTR [esp+0x28]\n\t"
        "fdiv DWORD PTR [esp+0x24]\n\t"
        "fld DWORD PTR [esp]\n\t"
        "fmul st,st(1)\n\t"
        "fadd DWORD PTR [esp+0x4]\n\t"
        "fstp DWORD PTR [eax]\n\t"
        "fld DWORD PTR [ecx+0x14]\n\t"
        "fsub DWORD PTR [ecx+0x4]\n\t"
        "fmul st,st(1)\n\t"
        "fadd DWORD PTR [ecx+0x4]\n\t"
        "mov DWORD PTR [eax+0xc],0x3f800000\n\t"
        "fstp DWORD PTR [eax+0x4]\n\t"
        "fmul DWORD PTR [esp+0x8]\n\t"
        "fadd DWORD PTR [esp+0xc]\n\t"
        "fstp DWORD PTR [eax+0x8]\n\t"
        ".L767280_7673e4_%=:\n\t"
        "mov al,0x1\n\t"
        "add esp,0x20\n\t"
        "ret\n\t"
        ".L767280_7673ea_%=:\n\t"
        "fstp st(0)\n\t"
        ".L767280_7673ec_%=:\n\t"
        "xor al,al\n\t"
        "add esp,0x20\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00494210, nfs::math::AxisAngleToAffine);
NFS_DIAGNOSTIC_CODE(0x00494210, nfs::math::AxisAngleToAffine);
NFS_BIND_CODE(0x00767280, nfs::math::IntersectSegmentsXZ);
NFS_DIAGNOSTIC_CODE(0x00767280, nfs::math::IntersectSegmentsXZ);
