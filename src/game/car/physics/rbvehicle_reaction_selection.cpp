#include "core/original_data/shared/shared_float_operands.h"
#include "game/car/physics/rbvehicle.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
const volatile Word& Cell(const void* base, unsigned offset = 0) {
    return *reinterpret_cast<const volatile Word*>(
        static_cast<const unsigned char*>(base) + offset);
}
using VectorReply = const float* NFS_THISCALL(void*);
using Touch = void NFS_THISCALL(void*);

template<class Fn> Fn* HeldSlot(unsigned table, unsigned offset) {
    return reinterpret_cast<Fn*>(Cell(reinterpret_cast<const void*>(table), offset));
}

// Three F32 differences; the next callback table is captured after FLD x
// but before FSUB x, exactly as in68BF05..29.
__attribute__((noipa))
unsigned DifferenceAndCapture(const float* contact, const float* position,
                              void* body, volatile float* difference) {
    unsigned table;
    asm volatile(
        "flds 0(%[contact])\n\t"
        "movl (%[body]), %[table]\n\t"
        "fsubs 0(%[position])\n\t"
        "fstps 0(%[out])\n\t"
        "flds 4(%[contact])\n\t"
        "fsubs 4(%[position])\n\t"
        "fstps 4(%[out])\n\t"
        "flds 8(%[contact])\n\t"
        "fsubs 8(%[position])\n\t"
        "fstps 8(%[out])"
        : [table] "=&r"(table)
        : [contact] "r"(contact), [position] "r"(position),
          [body] "r"(body), [out] "r"(difference)
        : "st", "memory");
    return table;
}

// The wide z+y+x sum is narrowed into the original incoming pointer word.
// Fetch the slot9C table before the final FADDP/FSTP, not after the store.
__attribute__((noipa))
unsigned ForwardAndCapture(const volatile float* difference, const float* axis,
                          void* body, volatile unsigned* originalWord) {
    unsigned table;
    asm volatile(
        "flds 8(%[delta])\n\t"
        "fmuls 8(%[axis])\n\t"
        "flds 4(%[delta])\n\t"
        "fmuls 4(%[axis])\n\t"
        "faddp %%st, %%st(1)\n\t"
        "flds 0(%[delta])\n\t"
        "fmuls 0(%[axis])\n\t"
        "movl (%[body]), %[table]\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fstps (%[home])"
        : [table] "=&r"(table)
        : [delta] "r"(difference), [axis] "r"(axis),
          [body] "r"(body), [home] "r"(originalWord)
        : "st", "st(1)", "memory");
    return table;
}

// Keep the second dot product wide, including conditional FCHS and both
// FCOMP operations. FNSTSW does not disturb TEST's CPU flags. Bit16 records
// forward>zero, while bits0..15 retain the final native comparison status.
__attribute__((noipa))
unsigned CompareReaction(const float* axis, const float* contact,
                         const volatile unsigned* originalWord) {
    unsigned result;
    asm volatile(
        "flds 8(%[axis])\n\t"
        "fmuls 20(%[contact])\n\t"
        "flds 4(%[axis])\n\t"
        "fmuls 16(%[contact])\n\t"
        "faddp %%st, %%st(1)\n\t"
        "flds 0(%[axis])\n\t"
        "fmuls 12(%[contact])\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fcoms %[zero]\n\t"
        "fnstsw %%ax\n\t"
        "testb $5, %%ah\n\t"
        "jp 1f\n\t"
        "fchs\n\t"
        "1: flds (%[home])\n\t"
        "fcomps %[zero]\n\t"
        "fnstsw %%ax\n\t"
        "fcomps %[limit]\n\t"
        "testb $0x41, %%ah\n\t"
        "fnstsw %%ax\n\t"
        "sete %%dl\n\t"
        "movzbl %%dl, %%edx\n\t"
        "shll $16, %%edx\n\t"
        "movzwl %%ax, %%eax\n\t"
        "orl %%edx, %%eax"
        : "=&a"(result)
        : [axis] "r"(axis), [contact] "r"(contact),
          [home] "r"(originalWord), [zero] "m"(*reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero))),
          [limit] "m"(*reinterpret_cast<const volatile float*>(NFS_AT(sharedFloat0p707)))
        : "edx", "cc", "st", "st(1)", "memory");
    return result;
}
}  // namespace

const float* RBVehicle::ChooseReactionIncoming(RBVehicle* self,
        volatile unsigned* originalWord, volatile float* difference) {
    auto* bytes = reinterpret_cast<unsigned char*>(self);
    void* const positionFace = bytes + 0x48;
    const float* const position =
        HeldSlot<VectorReply>(Cell(positionFace), 0x20)(positionFace);
    // Native EDI captures true S4 only after the first callback returns.
    const float* const contact = reinterpret_cast<const float*>(*originalWord);
    void* const body = bytes + 0x50;
    const unsigned axisTable = DifferenceAndCapture(contact, position, body, difference);
    const float* const axis = HeldSlot<VectorReply>(axisTable, 0x98)(body);
    const unsigned touchTable = ForwardAndCapture(difference, axis, body, originalWord);
    HeldSlot<Touch>(touchTable, 0x9c)(body);
    const float* const facing = HeldSlot<VectorReply>(Cell(body), 0x98)(body);
    const unsigned comparison = CompareReaction(facing, contact, originalWord);
    const bool inFront = (comparison & 0x10000u) != 0;
    // TEST AH05 has odd parity only for less; unordered takes the outer pair.
    const bool squareIsLess = (comparison & 0x0500u) == 0x0100u;
    const unsigned offset = inFront ? (squareIsLess ? 0x18u : 0x30u)
                                    : (squareIsLess ? 0u : 0x48u);
    const unsigned records = Cell(self, offsetof(RBVehicle, field_188));
    return reinterpret_cast<const float*>(records + offset);
}

const float* RBVehicle::ChooseReaction(const float* contact) {
    volatile unsigned originalWord = reinterpret_cast<unsigned>(contact);
    volatile float difference[3];
    return ChooseReactionIncoming(this, &originalWord, difference);
}

const float* NFS_THISCALL RBVehicle::ChooseReactionEntry(RBVehicle*, const float*) {
    asm volatile(
        "subl $12, %%esp\n\t.cfi_def_cfa_offset 16\n\t"
        "pushl %%ebx\n\t.cfi_def_cfa_offset 20\n\t.cfi_offset 3, -20\n\t"
        "pushl %%esi\n\t.cfi_def_cfa_offset 24\n\t.cfi_offset 6, -24\n\t"
        "pushl %%edi\n\t.cfi_def_cfa_offset 28\n\t.cfi_offset 7, -28\n\t"
        "pushl %%ebp\n\t.cfi_def_cfa_offset 32\n\t.cfi_offset 5, -32\n\t"
        "movl %%esp, %%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "leal 16(%%ebp), %%eax\n\t"
        "leal 32(%%ebp), %%edx\n\t"
        "andl $-16, %%esp\n\t"
        "subl $4, %%esp\n\t"
        "pushl %%eax\n\tpushl %%edx\n\tpushl %%ecx\n\t"
        "call %c[body]\n\t"
        "movl %%ebp, %%esp\n\t.cfi_def_cfa_register 4\n\t"
        "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa_offset 28\n\t"
        "popl %%edi\n\t.cfi_restore 7\n\t.cfi_def_cfa_offset 24\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_def_cfa_offset 20\n\t"
        "popl %%ebx\n\t.cfi_restore 3\n\t.cfi_def_cfa_offset 16\n\t"
        "addl $12, %%esp\n\t.cfi_def_cfa_offset 4\n\t"
        "ret $4"
        : : [body] "i"(&RBVehicle::ChooseReactionIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0068bef0, nfs::car::RBVehicle::ChooseReactionEntry);
NFS_DIAGNOSTIC_CODE(0x0068bef0, nfs::car::RBVehicle::ChooseReactionEntry);
