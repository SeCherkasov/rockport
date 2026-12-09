#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/table.h"
#include "core/x87.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// CatchupCheat, zAI.obj.

namespace nfs::ai {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00409390, 105 bytes. The catch-up cheat of a perp vehicle: +0x40 +
// +0x3C - 1 (0x0089096C) is rounded (`fst` at 0x0040939D); when the WIDE
// sum is not below 1 (`test ah,0x5` + `jp` at 0x004093AB) the factor is 1,
// when the rounded one is below zero (`test ah,0x41` + `jne` at
// 0x004093BE: only "0 greater" clears it) the factor is 0, else it is
// the rounded sum. The answer is the table at 0x008EB4FC read at +0x3C
// (0x006533B0, thiscall, `ret 0x4`, st(0)) times the factor, left wide.
// Thiscall, bare `ret`.
// The key is pushed as a word (`mov eax,[ecx+0x3c]; push eax`).
using Catchup409390TableFn = ::nfs::math::TableGetValueFn;

long double NFS_THISCALL CatchupCheat_409390(void* self) {
    float factor;
    unsigned rawKey;
    // Preserve 0x00409391..0x004093E6: memory-load order, caller CW,
    // the wide comparison after FST, and the second rounded comparison.
    // Capture the raw key before the final FSTP, as both original paths do.
    asm volatile(
        "flds 0x40(%[self])\n\t"
        "fadds 0x3c(%[self])\n\t"
        "fsubs %[one]\n\t"
        "fsts %[factor]\n\t"
        "fcomps %[one]\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x5, %%ah\n\t"
        "jp 1f\n\t"
        "flds %[factor]\n\t"
        "flds %[zero]\n\t"
        "fcomps %[factor]\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne 2f\n\t"
        "movl 0x3c(%[self]), %[key]\n\t"
        "fstp %%st(0)\n\t"
        "movl $0, %[factor]\n\t"
        "jmp 3f\n\t"
        "1:\n\t"
        "flds %[one]\n\t"
        "2:\n\t"
        "movl 0x3c(%[self]), %[key]\n\t"
        "fstps %[factor]\n\t"
        "3:"
        : [factor] "=&m"(factor), [key] "=&r"(rawKey)
        : [self] "r"(self),
          [one] "m"(Global<const float>(NFS_AT(sharedUnitAndBaseInterface))),
          [zero] "m"(Global<const float>(NFS_AT(sharedFloatZero)))
        : "eax", "st", "st(1)", "cc", "memory");
    volatile unsigned keyWord = rawKey;
    const unsigned forwardedKey = keyWord;
    long double value =
        ::nfs::Named<Catchup409390TableFn>(&::nfs::math::TableGetValue_6533b0)(
            reinterpret_cast<const void*>(NFS_AT(data_008EB4FC)),
            __builtin_bit_cast(float, forwardedKey));
    // The original multiplies ST(0) by the DWORD factor and returns wide.
    asm volatile("fmuls %[factor]"
                 : "+t"(value)
                 : [factor] "m"(factor));
    return value;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00409390, nfs::ai::CatchupCheat_409390);
NFS_DIAGNOSTIC_CODE(0x00409390, nfs::ai::CatchupCheat_409390);
