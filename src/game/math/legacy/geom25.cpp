#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/online_mixed_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/split_scalar_operands.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// The twenty-fifth slice of the band.
//
// The box transform is the standard way of carrying an axis-aligned box through
// a frame: every cell of the three-by-three is multiplied by both ends of the
// box's span along that row, and the smaller of the two products goes into the
// low corner while the larger goes into the high one. Both corners start from
// the frame's place. The whole of it is done on the x87 stack — six running
// totals held there at once — and the larger of each pair goes through a float
// on the way while the smaller stays at stack width. That asymmetry is not a
// mistake in the original, it falls out of which of the two products was
// spilled, so it is kept.
//
// The box is read and written through the same two pointers, so the reads all
// happen before any of the writes; the totals are held aside until the end.
//
// The weighted ramp walks sixteen slots, each holding a point one seventeenth
// further along between two ends, and adds the weighted value into a running
// total. The first two steps work the multiplier out on the stack — once, then
// doubled — and the rest read it from a constant. The last slot spends the step
// itself rather than a copy of it, which is why it is the last.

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

inline long double Wide(float value) { return value; }

// One `fst`/`fstp` of the original into four bytes. A `const float` name is
// not a narrowing at -O3 when the expression is already made of floats, and a
// cast is not one either; the volatile slot is.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// One slot of the ramp: the sample scaled by its weight and added onto what is
// already there. The weight and the running total are both floats in memory and
// the sample is still at stack width.
inline void AddSlot(void* totals, const void* weights, unsigned offset,
                    long double sample) {
    At<float>(totals, offset) =
        sample * At<float>(weights, offset) + At<float>(totals, offset);
}

}  // namespace

// An axis-aligned box carried through a frame, both corners rewritten where
// they stood. The frame is three rows of four floats with its place at forty
// eight, and the box is two triples: the low corner and the high one. Each
// corner ends up as the frame's place plus, for every row, the smaller — or the
// larger — of that row's cell times the two ends of the box's span.
void TransformBoundsInPlace(const void* frame, void* lowest, void* highest) {
    // Raw X/Y translation snapshots; EBX becomes the counter after pointer setup.
    // ECX ends at lowest+12, preserving all three original low-store addresses.
    // The product
    // overwrites the actual incoming matrix word, as in the original.
    // Six totals remain on x87 until the original six destination stores.
    unsigned scratch[2];
    asm volatile(
        "movl %[product], %%eax\n\t"
        "flds 0x30(%%eax)\n\t"
        "movl 0x34(%%eax), %%edx\n\t"
        "flds 0x34(%%eax)\n\t"
        "movl 0x30(%%eax), %%ecx\n\t"
        "flds 0x38(%%eax)\n\t"
        "movl %[lowest], %%ebx\n\t"
        "flds 0x38(%%eax)\n\t"
        "movl %[highest], %%edi\n\t"
        "movl %%edx, %[y]\n\t"
        "flds %[y]\n\t"
        "movl %%ecx, %[x]\n\t"
        "flds %[x]\n\t"
        "movl %%edi, %%esi\n\t"
        "movl %%ebx, %%ecx\n\t"
        "leal 8(%%eax), %%edx\n\t"
        "subl %%ebx, %%esi\n\t"
        "movl $3, %%ebx\n\t"
        "1: flds 0(%%ecx)\n\t"
        "fmuls -8(%%edx)\n\t"
        "flds 0(%%esi,%%ecx,1)\n\t"
        "fmuls -8(%%edx)\n\t"
        "fstps %[product]\n\t"
        "fcoms %[product]\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x5, %%ah\n\t"
        "jp 2f\n\t"
        "faddp %%st, %%st(6)\n\t"
        "fadds %[product]\n\t"
        "jmp 3f\n\t"
        "2: flds %[product]\n\t"
        "faddp %%st, %%st(7)\n\t"
        "faddp %%st, %%st(1)\n\t"
        "3: flds 0(%%ecx)\n\t"
        "fmuls -4(%%edx)\n\t"
        "flds 0(%%esi,%%ecx,1)\n\t"
        "fmuls -4(%%edx)\n\t"
        "fstps %[product]\n\t"
        "fcoms %[product]\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x5, %%ah\n\t"
        "jp 4f\n\t"
        "faddp %%st, %%st(5)\n\t"
        "flds %[product]\n\t"
        "jmp 5f\n\t"
        "4: flds %[product]\n\t"
        "faddp %%st, %%st(6)\n\t"
        "5: faddp %%st, %%st(2)\n\t"
        "flds 0(%%ecx)\n\t"
        "fmuls 0(%%edx)\n\t"
        "flds 0(%%esi,%%ecx,1)\n\t"
        "fmuls 0(%%edx)\n\t"
        "fstps %[product]\n\t"
        "fcoms %[product]\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x5, %%ah\n\t"
        "jp 6f\n\t"
        "faddp %%st, %%st(4)\n\t"
        "flds %[product]\n\t"
        "jmp 7f\n\t"
        "6: flds %[product]\n\t"
        "faddp %%st, %%st(5)\n\t"
        "7: addl $4, %%ecx\n\t"
        "faddp %%st, %%st(3)\n\t"
        "addl $16, %%edx\n\t"
        "decl %%ebx\n\t"
        "jne 1b\n\t"
        "fxch %%st(5)\n\t"
        "fstps -12(%%ecx)\n\t"
        "fxch %%st(3)\n\t"
        "fstps -8(%%ecx)\n\t"
        "fxch %%st(1)\n\t"
        "fstps -4(%%ecx)\n\t"
        "fxch %%st(2)\n\t"
        "fstps 0(%%edi)\n\t"
        "fstps 4(%%edi)\n\t"
        "fstps 8(%%edi)"
        : [x] "=m"(scratch[0]), [y] "=m"(scratch[1]),
          [product] "+m"(frame)
        : [lowest] "m"(lowest), [highest] "m"(highest)
        : "eax", "ebx", "ecx", "edx", "esi", "edi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
}

// Sixteen weighted samples of the way from one end to the other added onto a
// running total. The step is a seventeenth of the way, and slot after slot
// takes one more step than the last, so the sixteenth sample stops a
// seventeenth short of the far end rather than reaching it.
void AddWeightedRampBody(float first, float last, const void* weights,
                     void* totals) {
    const long double step = (last - Wide(first)) * Constant(NFS_AT_INT(sharedFloat0p05882353));

    AddSlot(totals, weights, 0x00, step + first);
    AddSlot(totals, weights, 0x04, (step + step) + first);
    AddSlot(totals, weights, 0x08, Constant(NFS_AT_INT(sharedFloat3)) * step + first);
    AddSlot(totals, weights, 0x0c, Constant(NFS_AT_INT(earlySharedFloatFour)) * step + first);
    AddSlot(totals, weights, 0x10, Constant(NFS_AT_INT(earlySharedFloatFive)) * step + first);
    AddSlot(totals, weights, 0x14, Constant(NFS_AT_INT(sharedFloat6)) * step + first);
    AddSlot(totals, weights, 0x18, Constant(NFS_AT_INT(sharedFloat7)) * step + first);
    AddSlot(totals, weights, 0x1c, Constant(NFS_AT_INT(earlySharedFloatEight)) * step + first);
    AddSlot(totals, weights, 0x20, Constant(NFS_AT_INT(earlySharedFloatNine)) * step + first);
    AddSlot(totals, weights, 0x24, Constant(NFS_AT_INT(earlySharedFloatTen)) * step + first);
    AddSlot(totals, weights, 0x28, Constant(NFS_AT_INT(sharedFloat11)) * step + first);
    AddSlot(totals, weights, 0x2c, Constant(NFS_AT_INT(sharedFloat12)) * step + first);
    AddSlot(totals, weights, 0x30, Constant(NFS_AT_INT(rdata_008C5DA0)) * step + first);
    AddSlot(totals, weights, 0x34, Constant(NFS_AT_INT(sharedFloat14)) * step + first);
    AddSlot(totals, weights, 0x38, Constant(NFS_AT_INT(earlySharedFloatFifteen)) * step + first);
    AddSlot(totals, weights, 0x3c, step * Constant(NFS_AT_INT(sharedFloat16)) + first);
}

// The thunk. 0x00822990 keeps a base pointer in edx and reads [edx+eax] out
// of it as soon as the call returns. See core/preserve.h.
NFS_KEEP_EDX_CDECL(4, AddWeightedRamp,
                   (float, float, const void*, void*),
                   AddWeightedRampBody)

}  // namespace nfs::math

NFS_BIND_CODE(0x006be800, nfs::math::TransformBoundsInPlace);
NFS_DIAGNOSTIC_CODE(0x006be800, nfs::math::TransformBoundsInPlace);
NFS_BIND_CODE(0x0082279f, nfs::math::AddWeightedRamp);
NFS_DIAGNOSTIC_CODE(0x0082279f, nfs::math::AddWeightedRamp);
