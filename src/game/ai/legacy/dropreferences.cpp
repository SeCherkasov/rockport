#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/ai/vehicles/aivehicle.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



namespace nfs::ai {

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


}  // namespace

// 0x004223E0. A slot in ten of the game's tables, and all ten answer the same
// way: take the number at +0x6EC, and if it is not above nought answer nought.
// Otherwise build a ten entry table out of the block at +0x6C4 -- with the
// reciprocal of that number, scaled, as its step -- and ask Table::GetValue
// where the place the caller named falls in it.
//
// The place is folded to its own size first, so the curve is read the same
// either side of nought. The five words the table is described by live on the
// stack and go nowhere: the descriptor is built for this one question and
// thrown away with the frame.
//
// The answer is the table's own and the original hands it on untouched --
// `call 0x6533b0` at 0x00422464, then `add esp,0x14; ret 0x4` -- so it leaves
// st(0) at full width. `make width` cannot see that: the value comes out of a
// call, and the check's model of the register stack stops there. The four
// vtable slots that hold this address are the only callers.
long double NFS_THISCALL AIVehicle_GetAcceleration(void* self, float place) {
    // The original tests the span before loading the incoming place as FP.
    // Keep the gate balanced and use its x87 status bits, including unordered.
    unsigned short comparison;
    asm volatile(
        "flds %[span]\n\t"
        "fcomps %[zero]\n\t"
        "fnstsw %%ax"
        : "=a"(comparison)
        : [span] "m"(At<float>(self, 0x6ec)),
          [zero] "m"(*reinterpret_cast<const float*>(NFS_AT_INT(sharedFloatZero)))
        : "cc", "st");
    if ((comparison & 0x4100u) != 0u) {
        long double answer;
        asm volatile("flds %[zero]"
            : "=t"(answer)
            : [zero] "m"(*reinterpret_cast<const float*>(NFS_AT_INT(sharedFloatZero))));
        return answer;
    }

    // The descriptor is five raw words. Its step is rounded once before the
    // place comparison. Both paths publish back into the incoming argument:
    // FCHS/FSTP for a negative place, otherwise the unchanged raw DWORD.
    unsigned described[5];
    unsigned placeWord;
    asm volatile("movl %[incoming], %%eax\n\tmovl %%eax, %[word]"
        : [word] "=m"(placeWord)
        : [incoming] "m"(place)
        : "eax", "memory");
    asm volatile(
        "movl %[span], %%eax\n\t"
        "movl %%eax, 8(%[table])\n\t"
        "flds 8(%[table])\n\t"
        "fdivrs %[scale]\n\t"
        "movl $10, 0(%[table])\n\t"
        "movl $0, 4(%[table])\n\t"
        "movl %[backing], 16(%[table])\n\t"
        "fstps 12(%[table])\n\t"
        "flds %[incoming]\n\t"
        "fcomps %[zero]\n\t"
        "fnstsw %%ax\n\t"
        "testb $5, %%ah\n\t"
        "jp 1f\n\t"
        "flds %[incoming]\n\t"
        "fchs\n\t"
        "fstps %[incoming]\n\t"
        "movl %[incoming], %%eax\n\t"
        "movl %%eax, %[place]\n\t"
        "jmp 2f\n\t"
        "1: movl %[place], %%eax\n\t"
        "movl %%eax, %[incoming]\n\t"
        "2:"
        : [descriptor] "=m"(described), [place] "+m"(placeWord),
          [incoming] "+m"(place)
        : [table] "r"(described),
          [backing] "r"(static_cast<unsigned char*>(self) + 0x6c4),
          [span] "m"(At<float>(self, 0x6ec)),
          [scale] "m"(*reinterpret_cast<const float*>(NFS_AT_INT(earlySharedFloatNine))),
          [zero] "m"(*reinterpret_cast<const float*>(NFS_AT_INT(sharedFloatZero)))
        : "eax", "cc", "memory", "st");

    // Original42244A/422464 push the raw argument word, then forward the
    // Table6533B0 ST0 answer without a store. The raw alias keeps that ABI.
    return ::nfs::CodeAt<long double NFS_THISCALL(void*, unsigned)>(0x006533b0u)(
        described, placeWord);
}


}  // namespace nfs::ai

NFS_BIND_CODE(0x004223e0, nfs::ai::AIVehicle_GetAcceleration);
NFS_DIAGNOSTIC_CODE(0x004223e0, nfs::ai::AIVehicle_GetAcceleration);
