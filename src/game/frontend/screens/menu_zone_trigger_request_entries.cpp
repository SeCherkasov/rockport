#include "game/frontend/screens/menuzonetrigger.h"

#include "core/hook.h"

namespace nfs::str { int Compare(const char* left, const char* right); }
namespace nfs::message {
void* NFS_THISCALL InitId_568fc0(void* self, unsigned payload);
}
namespace nfs::frontend {
// These aligned private packets capture the accepted provider's full physical
// EAX reply. Caller-saved residue equivalence to the original providers is not
// established. Only their documented arguments and accepted reply are used.
extern "C" unsigned __attribute__((naked, noipa))
MenuZoneOpenScreenWord(void*, unsigned, const char*) {
    asm volatile(
        "pushl %ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %ebp, -8\n\t"
        "movl %esp, %ebp\n\t.cfi_def_cfa_register %ebp\n\t"
        "andl $-16, %esp\n\tsubl $8, %esp\n\t"
        "pushl 16(%ebp)\n\tpushl 12(%ebp)\n\t"
        "movl 8(%ebp), %eax\n\tmovl %eax, %ecx\n\t"
        "call " NFS_ASM_CODE(6487616) "\n\t"
        "leave\n\t.cfi_def_cfa %esp, 4\n\t.cfi_restore %ebp\n\tret\n\t");
}
extern "C" unsigned NFS_THISCALL __attribute__((naked, noipa))
MenuZonePostNoticeWord(void*, unsigned) {
    asm volatile(
        "pushl %ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %ebp, -8\n\t"
        "movl %esp, %ebp\n\t.cfi_def_cfa_register %ebp\n\t"
        "andl $-16, %esp\n\tsubl $12, %esp\n\tpushl 8(%ebp)\n\t"
        "call " NFS_ASM_CODE(6638320) "\n\t"
        "leave\n\t.cfi_def_cfa %esp, 4\n\t.cfi_restore %ebp\n\tret $4\n\t");
}
extern "C" void* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
MenuZoneInitNotice(void* message, unsigned name) {
    return ::nfs::message::InitId_568fc0(message, name);
}
extern "C" unsigned __attribute__((noipa, force_align_arg_pointer))
MenuZoneEventRequestBody(void* secondary, volatile unsigned* incoming,
    volatile unsigned* stage, volatile unsigned* allocation, volatile unsigned* outgoing) {
    auto* self = reinterpret_cast<MenuZoneTrigger*>(reinterpret_cast<unsigned>(secondary) - 0x30u);
    return self->RequestEventBorrowed(incoming, stage, allocation, outgoing);
}
extern "C" unsigned __attribute__((noipa, force_align_arg_pointer))
MenuZoneActionRequestBody(void* secondary, volatile unsigned* stage,
    volatile unsigned* allocation, volatile unsigned* outgoing) {
    auto* self = reinterpret_cast<MenuZoneTrigger*>(reinterpret_cast<unsigned>(secondary) - 0x30u);
    return self->RequestActionBorrowed(stage, allocation, outgoing);
}
extern "C" unsigned long long __attribute__((noipa, force_align_arg_pointer))
MenuZoneShopRequestBody(void* secondary) {
    auto* self = reinterpret_cast<MenuZoneTrigger*>(reinterpret_cast<unsigned>(secondary) - 0x30u);
    return self->ClassifyRequestedShop();
}

// S-4 state, S-10 allocation scratch and late saved ESI/EBX retain their native
// homes. S-8/S-C handler metadata are reserved private control cells under the
// portable cleanup boundary. New private helper cells are not native homes.
unsigned NFS_THISCALL __attribute__((naked, noipa))
MenuZoneTrigger::RequestEventInfo(void*, void*) {
    asm volatile(
        "pushl $-1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "subl $8, %%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi, -24\n\t"
        "movl %%ecx, %%esi\n\t"
        "leal 4(%%esp), %%eax\n\tleal 16(%%esp), %%edx\n\tleal 24(%%esp), %%ecx\n\t"
        "subl $8, %%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "pushl %%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $28, %%esp\n\t.cfi_adjust_cfa_offset -28\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\t"
        "addl $16, %%esp\n\t.cfi_adjust_cfa_offset -16\n\tret $4\n\t"
        :: [body] "i"(&MenuZoneEventRequestBody) : "memory");
}
unsigned NFS_THISCALL __attribute__((naked, noipa))
MenuZoneTrigger::RequestAction(void*) {
    asm volatile(
        "pushl $-1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "subl $8, %%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebx, -24\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi, -28\n\t"
        "movl %%ecx, %%esi\n\t"
        "leal 8(%%esp), %%eax\n\tleal 20(%%esp), %%edx\n\t"
        "subl $8, %%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "pushl %%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $24, %%esp\n\t.cfi_adjust_cfa_offset -24\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\t"
        "popl %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%ebx\n\t"
        "addl $16, %%esp\n\t.cfi_adjust_cfa_offset -16\n\tret\n\t"
        :: [body] "i"(&MenuZoneActionRequestBody) : "memory");
}
unsigned NFS_THISCALL __attribute__((naked, noipa))
MenuZoneTrigger::RequestZoneInfo(void*, void*) {
    asm volatile(
        "subl $24, %%esp\n\t.cfi_adjust_cfa_offset 24\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi, -32\n\t"
        "movl %%ecx, %%esi\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[classify]\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "testl %%edx, %%edx\n\tjz 1f\n\t"
        // Native tagS-20 precedes fresh name, then tag-pointerS-18, then
        // nameS-24 and InitId's 20-byte message starting at S-14.
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl %%esp, %%eax\n\tmovl $0x20d60dbf, (%%eax)\n\t"
        "movl 0x14(%%esi), %%eax\n\tmovl %%esp, 8(%%esp)\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "leal 16(%%esp), %%ecx\n\tcall %P[initialize]\n\t.cfi_adjust_cfa_offset -4\n\t"
        "movl %%eax, %%ecx\n\tcall %P[post]\n\t.cfi_adjust_cfa_offset -4\n\t"
        "1:\n\tpopl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\t"
        "addl $24, %%esp\n\t.cfi_adjust_cfa_offset -24\n\tret $4\n\t"
        :: [classify] "i"(&MenuZoneShopRequestBody), [initialize] "i"(&MenuZoneInitNotice),
           [post] "i"(&MenuZonePostNoticeWord) : "memory");
}
extern "C" unsigned __attribute__((naked, noipa))
MenuZoneInsideWord(void*, const void*) {
    asm volatile(
        "pushl %ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %ebp, -8\n\t"
        "movl %esp, %ebp\n\t.cfi_def_cfa_register %ebp\n\t"
        "andl $-16, %esp\n\tsubl $8, %esp\n\t"
        "movl 8(%ebp), %eax\n\tpushl 12(%ebp)\n\tpushl %eax\n\t"
        "call " NFS_ASM_CODE(5328288) "\n\t"
        "leave\n\t.cfi_def_cfa %esp, 4\n\t.cfi_restore %ebp\n\tret\n\t");
}
extern "C" unsigned __attribute__((noipa, force_align_arg_pointer))
MenuZoneNameMatches(const char* actual, const char* requested) {
    return str::Compare(actual, requested) == 0 ? 1u : 0u;
}
unsigned NFS_THISCALL __attribute__((naked, noipa))
MenuZoneTrigger::IsPlayerInside(void*) {
    asm volatile(
        "movl 0xc(%%ecx), %%eax\n\t"
        "pushl $0x0280164f\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[inside]\n\taddl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret\n\t"
        :: [inside] "i"(&MenuZoneInsideWord) : "memory");
}
unsigned NFS_THISCALL __attribute__((naked, noipa))
MenuZoneTrigger::IsType(void*, const char*) {
    asm volatile(
        "movl 4(%%esp), %%eax\n\tmovl 0x14(%%ecx), %%ecx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[compare]\n\taddl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4\n\t"
        :: [compare] "i"(&MenuZoneNameMatches) : "memory");
}
// This slot has no scalar result; leave the incoming physical EAX untouched.
unsigned NFS_THISCALL __attribute__((naked, noipa))
MenuZoneTrigger::RequestPulse(void*) {
    asm volatile("movb $1, 0x1c(%ecx)\n\tret\n\t");
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x00569050, nfs::frontend::MenuZoneTrigger::RequestEventInfo);
NFS_DIAGNOSTIC_CODE(0x00569050, nfs::frontend::MenuZoneTrigger::RequestEventInfo);
NFS_BIND_CODE(0x00569100, nfs::frontend::MenuZoneTrigger::RequestZoneInfo);
NFS_DIAGNOSTIC_CODE(0x00569100, nfs::frontend::MenuZoneTrigger::RequestZoneInfo);
NFS_BIND_CODE(0x0058c640, nfs::frontend::MenuZoneTrigger::RequestAction);
NFS_DIAGNOSTIC_CODE(0x0058c640, nfs::frontend::MenuZoneTrigger::RequestAction);
NFS_BIND_CODE(0x00569010, nfs::frontend::MenuZoneTrigger::IsManagerField1960Empty);
NFS_DIAGNOSTIC_CODE(0x00569010, nfs::frontend::MenuZoneTrigger::IsManagerField1960Empty);
NFS_BIND_CODE(0x00569030, nfs::frontend::MenuZoneTrigger::IsPlayerInside);
NFS_DIAGNOSTIC_CODE(0x00569030, nfs::frontend::MenuZoneTrigger::IsPlayerInside);
NFS_BIND_CODE(0x00569170, nfs::frontend::MenuZoneTrigger::IsType);
NFS_DIAGNOSTIC_CODE(0x00569170, nfs::frontend::MenuZoneTrigger::IsType);
NFS_BIND_CODE(0x005a0640, nfs::frontend::MenuZoneTrigger::RequestPulse);
NFS_DIAGNOSTIC_CODE(0x005a0640, nfs::frontend::MenuZoneTrigger::RequestPulse);
