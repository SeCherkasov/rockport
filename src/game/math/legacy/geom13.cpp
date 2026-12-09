#include "game/math/geometry/legacy_geometry.h"
#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/time/published_clock_ticks.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
#define NFS_OBJ_DIRECT(object) (::nfs::copy::object)
#else
#define NFS_OBJ_DIRECT(object) NFS_OBJ(object)
#endif

// The thirteenth slice of the band.
//
// The determinant here takes its argument in a register and nowhere else —
// the original was given the matrix in eax and returns on the stack, so the
// declaration carries the register convention rather than the default one.
//
// Three of these take an absolute value the way the original does, with a
// compare against nought and a negate on the one side of it. That is not the
// same as a magnitude: a NaN is left alone, and so is a negative nought.
//
// The curve clamp keeps a multiplication by nought that cannot change an
// ordinary result. It can change an extraordinary one — an infinite step
// makes it a NaN — and it is the original's, so it stays.

namespace nfs::math {
namespace {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
constexpr float kPackedMatrixShortScale = 0x1p-13f;
constexpr auto kPackedMatrixShortScaleOperand = &kPackedMatrixShortScale;
#else
constexpr unsigned kPackedMatrixShortScaleOperand = 0x008ae864u;
#endif

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Doubled(long double value) { return value + value; }

inline long double Wide(float value) { return value; }

}  // namespace

// Four components each brought inside nought and one. The upper end is a
// select rather than a compare-and-store, so a NaN comes out as one; the
// lower end is a compare-and-store, so a NaN that got that far would come out
// as nought — it cannot, because the upper end already replaced it. The
// original writes each component twice, once with the upper end applied and
// again if the lower end fires, and the fourth writes its nought as an
// integer rather than as a float. Both are kept.
void ClampFourToUnit(void* vector) {
    for (unsigned offset = 0x00; offset <= 0x08; offset += 4) {
        const float value = At<float>(vector, offset) < Constant(NFS_AT_INT(sharedUnitAndBaseInterface))
                                ? At<float>(vector, offset)
                                : Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
        At<float>(vector, offset) = value;
        if (!(value > Constant(NFS_AT_INT(sharedFloatZero)))) {
            At<float>(vector, offset) = Constant(NFS_AT_INT(sharedFloatZero));
        }
    }

    const float last = At<float>(vector, 0x0c) < Constant(NFS_AT_INT(sharedUnitAndBaseInterface))
                           ? At<float>(vector, 0x0c)
                           : Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    ::nfs::StoreWord<float>(vector, 0x0c, last);
    if (!(last > Constant(NFS_AT_INT(sharedFloatZero)))) { At<unsigned>(vector, 0x0c) = 0; }
}

// Whether a point falls inside a triangle, in the plane of the first and
// third components; the vertices are sixteen bytes apart. The sign of the
// first edge picks one of two chains, and the two chains are the same three
// cross products with the comparisons the other way round. They are both
// written out because the original writes them both out, and because the
// operand order inside two of the products differs between them.
//
// Five determinant comparisons retain their original operand order and
// FNSTSW masks, including unordered results and the partial AL reply.
bool PointInsideTriangleXZ([[maybe_unused]] const void* point, [[maybe_unused]] const void* triangle) {
    // Preserve the original true argument words, ordered x87 operations,
    // raw publications and physical reply registers in one ordinary body.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov ecx,DWORD PTR [esp+0x8]\n\t"
        "mov edx,DWORD PTR [esp+0x4]\n\t"
        "fld DWORD PTR [edx+0x8]\n\t"
        "fsub DWORD PTR [ecx+0x18]\n\t"
        "fld DWORD PTR [ecx]\n\t"
        "fsub DWORD PTR [ecx+0x10]\n\t"
        "fmulp st(1),st\n\t"
        "fld DWORD PTR [edx]\n\t"
        "fsub DWORD PTR [ecx+0x10]\n\t"
        "fld DWORD PTR [ecx+0x8]\n\t"
        "fsub DWORD PTR [ecx+0x18]\n\t"
        "fmulp st(1),st\n\t"
        "fsubp st(1),st\n\t"
        "fcomp DWORD PTR " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"  // 0x00890968
        "fnstsw ax\n\t"
        "test ah,0x41\n\t"
        "jp L_00762d86_%=\n\t"
        "fld DWORD PTR [ecx+0x10]\n\t"
        "fsub DWORD PTR [ecx+0x20]\n\t"
        "fld DWORD PTR [edx+0x8]\n\t"
        "fsub DWORD PTR [ecx+0x28]\n\t"
        "fmulp st(1),st\n\t"
        "fld DWORD PTR [ecx+0x18]\n\t"
        "fsub DWORD PTR [ecx+0x28]\n\t"
        "fld DWORD PTR [edx]\n\t"
        "fsub DWORD PTR [ecx+0x20]\n\t"
        "fmulp st(1),st\n\t"
        "fsubp st(1),st\n\t"
        "fcomp DWORD PTR " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"  // 0x00890968
        "fnstsw ax\n\t"
        "test ah,0x41\n\t"
        "jp L_00762d83_%=\n\t"
        "fld DWORD PTR [edx+0x8]\n\t"
        "fsub DWORD PTR [ecx+0x8]\n\t"
        "fld DWORD PTR [ecx+0x20]\n\t"
        "fsub DWORD PTR [ecx]\n\t"
        "fmulp st(1),st\n\t"
        "fld DWORD PTR [ecx+0x28]\n\t"
        "fsub DWORD PTR [ecx+0x8]\n\t"
        "fld DWORD PTR [edx]\n\t"
        "fsub DWORD PTR [ecx]\n\t"
        "fmulp st(1),st\n\t"
        "fsubp st(1),st\n\t"
        "fcomp DWORD PTR " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"  // 0x00890968
        "fnstsw ax\n\t"
        "test ah,0x41\n\t"
        "jnp L_00762dd8_%=\n\t"
        "L_00762d83_%=:\n\t"
        "xor al,al\n\t"
        "ret\n\t"
        "L_00762d86_%=:\n\t"
        "fld DWORD PTR [edx+0x8]\n\t"
        "fsub DWORD PTR [ecx+0x28]\n\t"
        "fld DWORD PTR [ecx+0x10]\n\t"
        "fsub DWORD PTR [ecx+0x20]\n\t"
        "fmulp st(1),st\n\t"
        "fld DWORD PTR [ecx+0x18]\n\t"
        "fsub DWORD PTR [ecx+0x28]\n\t"
        "fld DWORD PTR [edx]\n\t"
        "fsub DWORD PTR [ecx+0x20]\n\t"
        "fmulp st(1),st\n\t"
        "fsubp st(1),st\n\t"
        "fcomp DWORD PTR " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"  // 0x00890968
        "fnstsw ax\n\t"
        "test ah,0x1\n\t"
        "jne L_00762d83_%=\n\t"
        "fld DWORD PTR [ecx+0x20]\n\t"
        "fsub DWORD PTR [ecx]\n\t"
        "fld DWORD PTR [edx+0x8]\n\t"
        "fsub DWORD PTR [ecx+0x8]\n\t"
        "fmulp st(1),st\n\t"
        "fld DWORD PTR [ecx+0x28]\n\t"
        "fsub DWORD PTR [ecx+0x8]\n\t"
        "fld DWORD PTR [edx]\n\t"
        "fsub DWORD PTR [ecx]\n\t"
        "fmulp st(1),st\n\t"
        "fsubp st(1),st\n\t"
        "fcomp DWORD PTR " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"  // 0x00890968
        "fnstsw ax\n\t"
        "test ah,0x1\n\t"
        "jne L_00762d83_%=\n\t"
        "L_00762dd8_%=:\n\t"
        "mov al,0x1\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// A pair of axis readings turned into one of four direction codes, and the
// code held down until it has been steady long enough — three seconds' worth
// of the tick the game counts in, unless the caller asks for the answer
// straight away. The larger axis in magnitude decides which pair of codes is
// in play and its sign decides which of the pair. A first call through here
// sets a bit in the flag word and clears the mark it compares against.
int NFS_THISCALL LatchStickDirection(void* self, unsigned char immediate) {
    if (!(Global<unsigned char>(NFS_AT(bss_00993F04)) & 1)) {
        NFS_OBJ(bss_00993F04) |= 1u;
        NFS_OBJ_DIRECT(bss_00993F00) = 0;
    }

    long double acrossSize = At<float>(self, 0x12c);
    if (acrossSize < Constant(NFS_AT_INT(sharedFloatZero))) { acrossSize = -acrossSize; }
    long double alongSize = At<float>(self, 0x124);
    if (alongSize < Constant(NFS_AT_INT(sharedFloatZero))) { alongSize = -alongSize; }

    int code;
    if (alongSize > acrossSize) {
        code = At<float>(self, 0x124) > Constant(NFS_AT_INT(sharedFloatZero)) ? 4 : 8;
    } else {
        code = At<float>(self, 0x12c) > Constant(NFS_AT_INT(sharedFloatZero)) ? 2 : 1;
    }

    const unsigned now = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
    if (code != Global<int>(NFS_AT(bss_00993EFC))) {
        Global<int>(NFS_AT(bss_00993EFC)) = code;
        NFS_OBJ_DIRECT(bss_00993F00) = now;
    }

    const int held = static_cast<int>(now - NFS_OBJ_DIRECT(bss_00993F00));
    if (held * Constant(NFS_AT_INT(sharedQuarterMillisecond)) > Constant(NFS_AT_INT(sharedFloat3))) { return code; }
    if (immediate) { return code; }
    return 0;
}

// The determinant of a four-by-four with sixteen-byte rows, expanded along
// the first row. The eight products of the last two rows are computed once
// and shared between the four minors; three of them are rounded to a float on
// the way through because the original ran out of stack registers and spilled
// them, and the other five are not.
//
// The answer is as wide as the stack top the original leaves it on: its last
// instruction that touches a value is `fsubp st(3),st` at 0x00493A9F, and
// nothing narrows it after. Its one caller reads it straight -- `fcom` at
// 0x00493B0E with no store in between -- so the width is part of what is
// handed over. Declared a float, this asked GCC for an `fstps`/`flds` pair
// before the return and gave out a number the original never produced; the
// stand saw it on 320 of 320 inputs.


// A cubic's two coefficients rebuilt so that neither end of its second
// derivative exceeds the limit given. Both ends are evaluated first — the
// near end at nought and the far end at the whole span — and either or both
// may be pulled back to the limit with its sign kept. If neither end was over
// the limit nothing is written at all.
void NFS_THISCALL ClampCurveEnds([[maybe_unused]] void* self,
                               [[maybe_unused]] float limit) {
    // Preserve the original x87 graph, true formal words and status gates.
    asm volatile(
        "subl $0xc, %%esp\n\t"
        "flds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
        "fdivs 0x24(%%ecx)\n\t"
        "fld %%st(0)\n\t"
        "flds 0x14(%%ecx)\n\t"
        "fadd %%st(0), %%st(0)\n\t"
        "fstps 0x8(%%esp)\n\t"
        "flds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "fmul %%st(1), %%st(0)\n\t"
        "fmuls 0x10(%%ecx)\n\t"
        "fmuls " NFS_ASM_AT(sharedFloat6, +0x0, 0x00891048) "\n\t"
        "fadds 0x8(%%esp)\n\t"
        "fmul %%st(1), %%st(0)\n\t"
        "fmulp %%st(0), %%st(1)\n\t"
        "fcoms " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "fsts 0x4(%%esp)\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x5, %%ah\n\t"
        "jp .LClampCurveEnds_46bd23_%=\n\t"
        "fchs\n\t"
        ".LClampCurveEnds_46bd23_%=:\n\t"
        "fstps (%%esp)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x24(%%ecx)\n\t"
        "fmuls 0x10(%%ecx)\n\t"
        "fmuls " NFS_ASM_AT(sharedFloat6, +0x0, 0x00891048) "\n\t"
        "fadds 0x8(%%esp)\n\t"
        "fmul %%st(1), %%st(0)\n\t"
        "fmulp %%st(0), %%st(1)\n\t"
        "fcoms " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "fld %%st(0)\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x5, %%ah\n\t"
        "jp .LClampCurveEnds_46bd4d_%=\n\t"
        "fchs\n\t"
        ".LClampCurveEnds_46bd4d_%=:\n\t"
        "flds (%%esp)\n\t"
        "xorb %%dl, %%dl\n\t"
        "fcomps 0x10(%%esp)\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne .LClampCurveEnds_46bd6e_%=\n\t"
        "flds (%%esp)\n\t"
        "movb $0x1, %%dl\n\t"
        "fdivs 0x4(%%esp)\n\t"
        "fmuls 0x10(%%esp)\n\t"
        "fstps 0x4(%%esp)\n\t"
        ".LClampCurveEnds_46bd6e_%=:\n\t"
        "fcoms 0x10(%%esp)\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne .LClampCurveEnds_46bd81_%=\n\t"
        "fdivp %%st(0), %%st(1)\n\t"
        "fmuls 0x10(%%esp)\n\t"
        "jmp .LClampCurveEnds_46bd87_%=\n\t"
        ".LClampCurveEnds_46bd81_%=:\n\t"
        "testb %%dl, %%dl\n\t"
        "fstp %%st(0)\n\t"
        "je .LClampCurveEnds_46bdb0_%=\n\t"
        ".LClampCurveEnds_46bd87_%=:\n\t"
        "flds 0x24(%%ecx)\n\t"
        "fld %%st(0)\n\t"
        "fmulp %%st(0), %%st(1)\n\t"
        "flds 0x4(%%esp)\n\t"
        "fmul %%st(1), %%st(0)\n\t"
        "flds " NFS_ASM_AT(cameraCurveHalfRecord, +0x0, 0x00894594) "\n\t"
        "fmul %%st(1), %%st(0)\n\t"
        "fstps 0x14(%%ecx)\n\t"
        "fxch %%st(1)\n\t"
        "fmul %%st(2), %%st(0)\n\t"
        "fsub %%st(1), %%st(0)\n\t"
        "fmuls " NFS_ASM_AT(sharedFloatOneSixth, +0x0, 0x00894210) "\n\t"
        "fstps 0x10(%%ecx)\n\t"
        "fstp %%st(0)\n\t"
        ".LClampCurveEnds_46bdb0_%=:\n\t"
        "fstp %%st(0)\n\t"
        "addl $0xc, %%esp\n\t"
        "ret $0x4\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                  "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// The rectangle three points span in the plane of the first and third
// components: the two smallest first, then the two largest. The third point
// starts each of the four running values, so a NaN in it survives to the
// answer while a NaN in either of the other two is passed over.


// Nine signed sixteen-bit words unpacked into the three rows of a matrix with
// a stride of sixteen, each scaled by 1/8192 —
// the fixed point the packed form is kept in. The fourth column of each row
// is cleared; the fourth row is not touched at all.
__attribute__((naked)) void* NFS_THISCALL UnpackShortRowsToMatrix([[maybe_unused]] const void* self, [[maybe_unused]] void* result) {
    // Preserve ordered three-deep x87 rows, nine live scale reads, and
    // the original scratch writes through the consumed incoming argument word.
    __asm__ volatile(
        ".byte 0x51 # push ecx\n\t"
        ".byte 0xf,0xbf,0x41,0x2e # movsx eax, word ptr [ecx + 0x2e]\n\t"
        ".byte 0xf,0xbf,0x51,0x30 # movsx edx, word ptr [ecx + 0x30]\n\t"
        ".byte 0x89,0x4,0x24 # mov dword ptr [esp], eax\n\t"
        ".byte 0xf,0xbf,0x41,0x2c # movsx eax, word ptr [ecx + 0x2c]\n\t"
        ".byte 0xdb,0x4,0x24 # fild dword ptr [esp]\n\t"
        ".byte 0x89,0x14,0x24 # mov dword ptr [esp], edx\n\t"
        ".byte 0x56 # push esi\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x8ae864]\n\t"
        ".long %c[short_scale]\n\t"
        ".byte 0x33,0xd2 # xor edx, edx\n\t"
        ".byte 0xdb,0x44,0x24,0x4 # fild dword ptr [esp + 4]\n\t"
        ".byte 0x89,0x44,0x24,0x4 # mov dword ptr [esp + 4], eax\n\t"
        ".byte 0x8b,0x44,0x24,0xc # mov eax, dword ptr [esp + 0xc]\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x8ae864]\n\t"
        ".long %c[short_scale]\n\t"
        ".byte 0x89,0x50,0xc # mov dword ptr [eax + 0xc], edx\n\t"
        ".byte 0xdb,0x44,0x24,0x4 # fild dword ptr [esp + 4]\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x8ae864]\n\t"
        ".long %c[short_scale]\n\t"
        ".byte 0xd9,0x18 # fstp dword ptr [eax]\n\t"
        ".byte 0xd9,0xc9 # fxch st(1)\n\t"
        ".byte 0xd9,0x58,0x4 # fstp dword ptr [eax + 4]\n\t"
        ".byte 0xd9,0x58,0x8 # fstp dword ptr [eax + 8]\n\t"
        ".byte 0xf,0xbf,0x71,0x34 # movsx esi, word ptr [ecx + 0x34]\n\t"
        ".byte 0x89,0x74,0x24,0xc # mov dword ptr [esp + 0xc], esi\n\t"
        ".byte 0xf,0xbf,0x71,0x36 # movsx esi, word ptr [ecx + 0x36]\n\t"
        ".byte 0xdb,0x44,0x24,0xc # fild dword ptr [esp + 0xc]\n\t"
        ".byte 0x89,0x74,0x24,0xc # mov dword ptr [esp + 0xc], esi\n\t"
        ".byte 0xf,0xbf,0x71,0x32 # movsx esi, word ptr [ecx + 0x32]\n\t"
        ".byte 0x89,0x50,0x1c # mov dword ptr [eax + 0x1c], edx\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x8ae864]\n\t"
        ".long %c[short_scale]\n\t"
        ".byte 0xdb,0x44,0x24,0xc # fild dword ptr [esp + 0xc]\n\t"
        ".byte 0x89,0x74,0x24,0xc # mov dword ptr [esp + 0xc], esi\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x8ae864]\n\t"
        ".long %c[short_scale]\n\t"
        ".byte 0xdb,0x44,0x24,0xc # fild dword ptr [esp + 0xc]\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x8ae864]\n\t"
        ".long %c[short_scale]\n\t"
        ".byte 0xd9,0x58,0x10 # fstp dword ptr [eax + 0x10]\n\t"
        ".byte 0xd9,0xc9 # fxch st(1)\n\t"
        ".byte 0xd9,0x58,0x14 # fstp dword ptr [eax + 0x14]\n\t"
        ".byte 0xd9,0x58,0x18 # fstp dword ptr [eax + 0x18]\n\t"
        ".byte 0xf,0xbf,0x71,0x3a # movsx esi, word ptr [ecx + 0x3a]\n\t"
        ".byte 0x89,0x74,0x24,0xc # mov dword ptr [esp + 0xc], esi\n\t"
        ".byte 0xf,0xbf,0x71,0x3c # movsx esi, word ptr [ecx + 0x3c]\n\t"
        ".byte 0xdb,0x44,0x24,0xc # fild dword ptr [esp + 0xc]\n\t"
        ".byte 0xf,0xbf,0x49,0x38 # movsx ecx, word ptr [ecx + 0x38]\n\t"
        ".byte 0x89,0x74,0x24,0xc # mov dword ptr [esp + 0xc], esi\n\t"
        ".byte 0x89,0x50,0x2c # mov dword ptr [eax + 0x2c], edx\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x8ae864]\n\t"
        ".long %c[short_scale]\n\t"
        ".byte 0x5e # pop esi\n\t"
        ".byte 0xdb,0x44,0x24,0x8 # fild dword ptr [esp + 8]\n\t"
        ".byte 0x89,0x4c,0x24,0x8 # mov dword ptr [esp + 8], ecx\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x8ae864]\n\t"
        ".long %c[short_scale]\n\t"
        ".byte 0xdb,0x44,0x24,0x8 # fild dword ptr [esp + 8]\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x8ae864]\n\t"
        ".long %c[short_scale]\n\t"
        ".byte 0xd9,0x58,0x20 # fstp dword ptr [eax + 0x20]\n\t"
        ".byte 0xd9,0xc9 # fxch st(1)\n\t"
        ".byte 0xd9,0x58,0x24 # fstp dword ptr [eax + 0x24]\n\t"
        ".byte 0xd9,0x58,0x28 # fstp dword ptr [eax + 0x28]\n\t"
        ".byte 0x59 # pop ecx\n\t"
        ".byte 0xc2,0x4,0x0 # ret 4\n\t"
        : : [short_scale] "i"(kPackedMatrixShortScaleOperand)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::math

NFS_BIND_CODE(0x006c7340, nfs::math::ClampFourToUnit);
NFS_DIAGNOSTIC_CODE(0x006c7340, nfs::math::ClampFourToUnit);
NFS_BIND_CODE(0x00762d00, nfs::math::PointInsideTriangleXZ);
NFS_DIAGNOSTIC_CODE(0x00762d00, nfs::math::PointInsideTriangleXZ);
NFS_BIND_CODE(0x007011e0, nfs::math::LatchStickDirection);
NFS_DIAGNOSTIC_CODE(0x007011e0, nfs::math::LatchStickDirection);
NFS_BIND_CODE(0x004939d0, nfs::math::MatrixDeterminant);
NFS_DIAGNOSTIC_CODE(0x004939d0, nfs::math::MatrixDeterminant);
NFS_BIND_CODE(0x0046bce0, nfs::math::ClampCurveEnds);
NFS_DIAGNOSTIC_CODE(0x0046bce0, nfs::math::ClampCurveEnds);
NFS_BIND_CODE(0x007641f0, nfs::math::BoundThreePointsXZ);
NFS_DIAGNOSTIC_CODE(0x007641f0, nfs::math::BoundThreePointsXZ);
NFS_BIND_CODE(0x006beeb0, nfs::math::UnpackShortRowsToMatrix);
NFS_DIAGNOSTIC_CODE(0x006beeb0, nfs::math::UnpackShortRowsToMatrix);
