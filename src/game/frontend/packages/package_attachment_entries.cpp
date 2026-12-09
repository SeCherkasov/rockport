#include "game/frontend/packages/package_attachment.h"

#include "core/hook.h"

namespace nfs::frontend {
extern "C" unsigned __attribute__((noipa, force_align_arg_pointer))
PackageAttachmentDepartBody(FEPackage* package, volatile PackageAttachmentPacket* packet) {
    return package->AnnounceAttachmentDepartureBorrowed(*packet);
}
extern "C" unsigned __attribute__((noipa, force_align_arg_pointer))
PackageAttachmentArriveBody(FEPackage* package, FEObject* heldObject,
                           unsigned departureReply, volatile PackageAttachmentPacket* packet) {
    return package->PublishAttachmentBorrowed(heldObject, departureReply, *packet);
}

// Aligned private forwarding packet. EDX is a stable source pointer while all
// five words are pushed; no stack-relative operand changes under those pushes.
extern "C" unsigned __attribute__((naked, noipa))
PackageAttachmentQueueReply(FEngine*, const volatile PackageAttachmentPacket*) {
    asm volatile(
        "pushl %ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %ebp, -8\n\t"
        "movl %esp, %ebp\n\t.cfi_def_cfa_register %ebp\n\t"
        "andl $-16, %esp\n\tsubl $12, %esp\n\t"
        "movl 8(%ebp), %ecx\n\tmovl 12(%ebp), %edx\n\t"
        "pushl 16(%edx)\n\tpushl 12(%edx)\n\tpushl 8(%edx)\n\t"
        "pushl 4(%edx)\n\tpushl 0(%edx)\n\t"
        "call " NFS_ASM_CODE(5994368) "\n\t"
        "leave\n\t.cfi_def_cfa %esp, 4\n\t.cfi_restore %ebp\n\tret\n\t");
}

unsigned NFS_THISCALL __attribute__((naked, noipa))
FEPackage::SetAttachedObject(FEPackage*, FEObject*, unsigned char) {
    asm volatile(
        // Native AL is read before writing saved ESI. The silent arm keeps
        // incoming upper EAX and EDX, and returns the late attachment in ECX.
        "movb 8(%%esp), %%al\n\ttestb %%al, %%al\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi, -8\n\t"
        "movl %%ecx, %%esi\n\tjnz 2f\n\t"
        "movl 8(%%esp), %%ecx\n\tmovl %%ecx, 140(%%esi)\n\tjmp 3f\n\t"
        "2: subl $20, %%esp\n\t.cfi_adjust_cfa_offset 20\n\t"
        "movl %%esp, %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[depart]\n\taddl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "addl $20, %%esp\n\t.cfi_adjust_cfa_offset -20\n\t"
        // EDI S-8 is written only after all departure posts. The original S4
        // attachment is then read late and held through both arrival posts.
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%edi, -12\n\t"
        "movl 12(%%esp), %%edi\n\t"
        "subl $20, %%esp\n\t.cfi_adjust_cfa_offset 20\n\t"
        "movl %%esp, %%edx\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[arrive]\n\taddl $16, %%esp\n\t.cfi_adjust_cfa_offset -16\n\t"
        "addl $20, %%esp\n\t.cfi_adjust_cfa_offset -20\n\t"
        "popl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%edi\n\t"
        "3: popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\tret $8\n\t"
        :: [depart] "i"(&PackageAttachmentDepartBody),
           [arrive] "i"(&PackageAttachmentArriveBody) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b8610, nfs::frontend::FEPackage::SetAttachedObject);
NFS_DIAGNOSTIC_CODE(0x005b8610, nfs::frontend::FEPackage::SetAttachedObject);
