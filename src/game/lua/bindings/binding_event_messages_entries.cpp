#include "game/lua/bindings/binding_event_messages.h"
#include "core/hook.h"

namespace nfs::lua {
// Keep the caller's actual payload words available across the kind callback.
__attribute__((naked, noipa)) void* NFS_THISCALL BindingEventMessages::SpeedTrap(void*, unsigned, unsigned, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
                 : : [body] "i"(&InitializeSpeedTrap) : "memory");
}
__attribute__((naked, noipa)) void* NFS_THISCALL BindingEventMessages::RacePlacement(void*, unsigned, unsigned, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
                 : : [body] "i"(&InitializeRacePlacement) : "memory");
}
__attribute__((naked, noipa)) void* NFS_THISCALL BindingEventMessages::CopsEnabled(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : [body] "i"(&InitializeCopsEnabled) : "memory");
}
} // namespace nfs::lua
NFS_BIND_CODE(0x006043d0, nfs::lua::BindingEventMessages::SpeedTrap);
NFS_DIAGNOSTIC_CODE(0x006043d0, nfs::lua::BindingEventMessages::SpeedTrap);
NFS_BIND_CODE(0x006044c0, nfs::lua::BindingEventMessages::RacePlacement);
NFS_DIAGNOSTIC_CODE(0x006044c0, nfs::lua::BindingEventMessages::RacePlacement);
NFS_BIND_CODE(0x00604610, nfs::lua::BindingEventMessages::CopsEnabled);
NFS_DIAGNOSTIC_CODE(0x00604610, nfs::lua::BindingEventMessages::CopsEnabled);
