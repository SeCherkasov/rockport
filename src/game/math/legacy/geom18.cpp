#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// The eighteenth slice of the band.
//
// Two more quaternion spreads, both writing into the object and both taking
// the quaternion apart as four separate arguments rather than through a
// pointer. They differ in where the scale goes: the second scales by row,
// where geom17's copy scales by column. That is not a rewrite of the same
// thing, so the two are kept apart.
//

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

inline long double Doubled(long double value) { return value + value; }

inline long double Wide(float value) { return value; }

// One `fst`/`fstp` of the original into four bytes. Neither a `const float`
// name nor a `static_cast<float>` narrows anything at -O3 when GCC already
// holds the value in a register it considers narrow enough; the volatile slot
// does.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// A four-byte move that is NOT the same thing as an assignment between two
// floats, and the difference is visible only on a signalling NaN. Where the
// original moves a word with `mov` the payload survives; where it goes
// `fld`/`fstp` the coprocessor quietens it. Both forms appear in this file,
// sometimes on two components of the same answer, so neither can be written as
// a plain `=` and left to the code generator.
inline unsigned WordOf(const void* source, unsigned offset) {
    return At<unsigned>(source, offset);
}

inline unsigned BitsOf(float value) {
    unsigned bits = 0;
    __builtin_memcpy(&bits, &value, sizeof bits);
    return bits;
}

inline float ThroughCoprocessor(float value) { return Narrow(Wide(value)); }

}  // namespace

// A quaternion given as four floats, spread into the object's three rows of
// four with a place taken as three raw words. The diagonal takes the sum of
// two squares away in one step. Six of the nine products go through a float
// and three stay at full stack width.


// The same spread with each of the three rows scaled by one component of a
// scale — by row, not by column. Everything else is the build above.


// Which of a matrix's three rows reaches furthest in the ground plane, given
// back both as that row's two components with a nought between them and a one
// after, and as its number in a second place. Ties go to the earlier row, and
// a length that is not a number loses every comparison it takes part in, so
// the answer falls through to the last row.
void PickLongestRowXZ(const void* rows, void* result, void* which) {
    const float leadAlong = At<float>(rows, 0x00);
    const long double leadThrough = At<float>(rows, 0x08);
    const float middleAlong = At<float>(rows, 0x10);
    const float middleThrough = At<float>(rows, 0x18);
    const float lastAlong = At<float>(rows, 0x20);
    const float lastThrough = At<float>(rows, 0x28);

    const float lead = leadThrough * leadThrough + Wide(leadAlong) * leadAlong;
    const float middle =
        middleThrough * Wide(middleThrough) + middleAlong * Wide(middleAlong);
    const float last =
        lastThrough * Wide(lastThrough) + lastAlong * Wide(lastAlong);

    // The first row is the odd one again: its through-component has been on
    // the register stack since 0x00499999 and is put down with `fstp` at
    // 0x00499A31, so it goes through the coprocessor like the along one. For
    // the other two rows only the along-component does -- `fld`/`fstp` at
    // 0x00499A61 and 0x00499A87 -- while the through-component is moved as a
    // word (`mov ecx,[esp+0x10]`, `mov [eax+8],ecx`).
    if (lead >= middle && lead >= last) {
        At<int>(which, 0) = 0;
        At<float>(result, 0x00) = ThroughCoprocessor(leadAlong);
        At<int>(result, 0x04) = 0;
        At<unsigned>(result, 0x08) = BitsOf(Narrow(leadThrough));
        At<unsigned>(result, 0x0c) = 0x3f800000u;
        return;
    }

    if (middle >= lead && middle >= last) {
        At<int>(which, 0) = 1;
        At<float>(result, 0x00) = ThroughCoprocessor(middleAlong);
        At<unsigned>(result, 0x08) = WordOf(rows, 0x18);
    } else {
        At<int>(which, 0) = 2;
        At<float>(result, 0x00) = ThroughCoprocessor(lastAlong);
        At<unsigned>(result, 0x08) = WordOf(rows, 0x28);
    }

    At<int>(result, 0x04) = 0;
    At<unsigned>(result, 0x0c) = 0x3f800000u;
}

// Three consecutive eight-byte records read as triples of signed words, each
// word scaled by a hundred and twenty-eighth and offset by a base point, laid
// out as three rows of four with a nought in every fourth slot. The two bytes
// that follow the last triple are copied across as a pair.
void NFS_THISCALL ExpandShortTriplesFromBase(const void* self, [[maybe_unused]] unsigned index,
                                             [[maybe_unused]] const void* base, [[maybe_unused]] void* result) {
    // Preserve the original true argument words, ordered x87 operations,
    // raw publications and physical reply registers in one ordinary body.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax,DWORD PTR [esp+0x4]\n\t"
        "mov edx,DWORD PTR [esp+0x8]\n\t"
        "lea eax,[ecx+eax*8]\n\t"
        "movsx ecx,WORD PTR [eax]\n\t"
        "mov DWORD PTR [esp+0x4],ecx\n\t"
        "mov ecx,DWORD PTR [esp+0xc]\n\t"
        "fild DWORD PTR [esp+0x4]\n\t"
        "push esi\n\t"
        "add eax,0x8\n\t"
        "push edi\n\t"
        "fmul DWORD PTR " NFS_ASM_AT(data_00905CF4, +0x0, 0x00905cf4) "\n\t"  // 0x00905cf4
        "add eax,0x8\n\t"
        "fadd DWORD PTR [edx]\n\t"
        "fstp DWORD PTR [ecx]\n\t"
        "movsx esi,WORD PTR [eax-0xe]\n\t"
        "mov DWORD PTR [esp+0xc],esi\n\t"
        "fild DWORD PTR [esp+0xc]\n\t"
        "fmul DWORD PTR " NFS_ASM_AT(data_00905CF4, +0x0, 0x00905cf4) "\n\t"  // 0x00905cf4
        "fadd DWORD PTR [edx+0x4]\n\t"
        "fstp DWORD PTR [ecx+0x4]\n\t"
        "movsx esi,WORD PTR [eax-0xc]\n\t"
        "mov DWORD PTR [esp+0xc],esi\n\t"
        "xor esi,esi\n\t"
        "fild DWORD PTR [esp+0xc]\n\t"
        "fmul DWORD PTR " NFS_ASM_AT(data_00905CF4, +0x0, 0x00905cf4) "\n\t"  // 0x00905cf4
        "fadd DWORD PTR [edx+0x8]\n\t"
        "mov DWORD PTR [ecx+0xc],esi\n\t"
        "fstp DWORD PTR [ecx+0x8]\n\t"
        "movsx edi,WORD PTR [eax-0x8]\n\t"
        "mov DWORD PTR [esp+0xc],edi\n\t"
        "fild DWORD PTR [esp+0xc]\n\t"
        "fmul DWORD PTR " NFS_ASM_AT(data_00905CF4, +0x0, 0x00905cf4) "\n\t"  // 0x00905cf4
        "fadd DWORD PTR [edx]\n\t"
        "fstp DWORD PTR [ecx+0x10]\n\t"
        "movsx edi,WORD PTR [eax-0x6]\n\t"
        "mov DWORD PTR [esp+0xc],edi\n\t"
        "fild DWORD PTR [esp+0xc]\n\t"
        "fmul DWORD PTR " NFS_ASM_AT(data_00905CF4, +0x0, 0x00905cf4) "\n\t"  // 0x00905cf4
        "fadd DWORD PTR [edx+0x4]\n\t"
        "fstp DWORD PTR [ecx+0x14]\n\t"
        "movsx edi,WORD PTR [eax-0x4]\n\t"
        "mov DWORD PTR [esp+0xc],edi\n\t"
        "pop edi\n\t"
        "fild DWORD PTR [esp+0x8]\n\t"
        "fmul DWORD PTR " NFS_ASM_AT(data_00905CF4, +0x0, 0x00905cf4) "\n\t"  // 0x00905cf4
        "fadd DWORD PTR [edx+0x8]\n\t"
        "mov DWORD PTR [ecx+0x1c],esi\n\t"
        "fstp DWORD PTR [ecx+0x18]\n\t"
        "movsx esi,WORD PTR [eax]\n\t"
        "mov DWORD PTR [esp+0x8],esi\n\t"
        "fild DWORD PTR [esp+0x8]\n\t"
        "fmul DWORD PTR " NFS_ASM_AT(data_00905CF4, +0x0, 0x00905cf4) "\n\t"  // 0x00905cf4
        "fadd DWORD PTR [edx]\n\t"
        "fstp DWORD PTR [ecx+0x20]\n\t"
        "movsx esi,WORD PTR [eax+0x2]\n\t"
        "mov DWORD PTR [esp+0x8],esi\n\t"
        "fild DWORD PTR [esp+0x8]\n\t"
        "fmul DWORD PTR " NFS_ASM_AT(data_00905CF4, +0x0, 0x00905cf4) "\n\t"  // 0x00905cf4
        "fadd DWORD PTR [edx+0x4]\n\t"
        "fstp DWORD PTR [ecx+0x24]\n\t"
        "movsx esi,WORD PTR [eax+0x4]\n\t"
        "mov DWORD PTR [esp+0x8],esi\n\t"
        "pop esi\n\t"
        "fild DWORD PTR [esp+0x4]\n\t"
        "fmul DWORD PTR " NFS_ASM_AT(data_00905CF4, +0x0, 0x00905cf4) "\n\t"  // 0x00905cf4
        "fadd DWORD PTR [edx+0x8]\n\t"
        "fstp DWORD PTR [ecx+0x28]\n\t"
        "mov dl,BYTE PTR [eax+0x6]\n\t"
        "mov al,BYTE PTR [eax+0x7]\n\t"
        "mov BYTE PTR [esp+0x4],dl\n\t"
        "mov BYTE PTR [esp+0x5],al\n\t"
        "mov dx,WORD PTR [esp+0x4]\n\t"
        "mov WORD PTR [ecx+0x2c],dx\n\t"
        "ret 0xc\n\t"
        ".att_syntax prefix"
        : "+c"(self)
        :
        : "eax", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}



}  // namespace nfs::math

NFS_BIND_CODE(0x00499990, nfs::math::PickLongestRowXZ);
NFS_DIAGNOSTIC_CODE(0x00499990, nfs::math::PickLongestRowXZ);
NFS_BIND_CODE(0x00762530, nfs::math::ExpandShortTriplesFromBase);
NFS_DIAGNOSTIC_CODE(0x00762530, nfs::math::ExpandShortTriplesFromBase);
