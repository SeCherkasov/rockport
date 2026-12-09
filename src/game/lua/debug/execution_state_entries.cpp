#include "game/lua/debug/execution_state.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::lua {

int __attribute__((naked, noipa)) NFS_REGPARM3 Index_6062a0(void*) {
    asm volatile("pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&DebugExecution::InstructionIndex) : "memory");
}

int __attribute__((naked, noipa)) NFS_REGPARM3 Lookup_6062d0(void*) {
    asm volatile("pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&DebugExecution::CurrentLine) : "memory");
}

void __attribute__((naked, noipa)) Restore_606310(void*) {
    asm volatile("jmp %P0" :: "i"(&DebugExecution::InitializeHookPositions) : "memory");
}

int __attribute__((naked, noipa)) Arm_606350(void*, void*, int, int) {
    asm volatile("jmp %P0" :: "i"(&DebugExecution::SetHook) : "memory");
}

unsigned __attribute__((naked, noipa)) Get_6063a0(void*) {
    asm volatile("jmp %P0" :: "i"(&DebugExecution::HookMask) : "memory");
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x006062a0, nfs::lua::Index_6062a0);
NFS_DIAGNOSTIC_CODE(0x006062a0, nfs::lua::Index_6062a0);
NFS_BIND_CODE(0x006062d0, nfs::lua::Lookup_6062d0);
NFS_DIAGNOSTIC_CODE(0x006062d0, nfs::lua::Lookup_6062d0);
NFS_BIND_CODE(0x00606310, nfs::lua::Restore_606310);
NFS_DIAGNOSTIC_CODE(0x00606310, nfs::lua::Restore_606310);
NFS_BIND_CODE(0x00606350, nfs::lua::Arm_606350);
NFS_DIAGNOSTIC_CODE(0x00606350, nfs::lua::Arm_606350);
NFS_BIND_CODE(0x006063a0, nfs::lua::Get_6063a0);
NFS_DIAGNOSTIC_CODE(0x006063a0, nfs::lua::Get_6063a0);
