#include "game/frontend/screens/main_menu_transition.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::main_menu_transition_entries {
unsigned __attribute__((noipa, force_align_arg_pointer)) Body(volatile unsigned* incoming) {
    return MainMenuTransition::RequestBorrowed(incoming);
}
unsigned __attribute__((naked, noipa)) Request(unsigned, unsigned, unsigned,
        unsigned, unsigned, unsigned, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&Body) : "eax", "memory");
}
}
NFS_BIND_CODE(0x00527940, nfs::frontend::main_menu_transition_entries::Request);
NFS_DIAGNOSTIC_CODE(0x00527940, nfs::frontend::main_menu_transition_entries::Request);
