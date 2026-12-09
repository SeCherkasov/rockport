#include "game/frontend/resources/hud_layout_resources.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::hud_layout_entries {
unsigned __attribute__((noipa, force_align_arg_pointer)) MinimapBody(unsigned originalEax, volatile unsigned* incoming) {
    return HudLayoutResources::MinimapArguments(originalEax, incoming);
}
unsigned __attribute__((noipa, force_align_arg_pointer)) LinesBody(volatile unsigned* incoming) {
    return HudLayoutResources::DragLineArguments(incoming);
}
unsigned __attribute__((naked, noipa)) Minimap(int, char*, int, char*, int) {
    asm volatile("leal 4(%%esp), %%edx\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
                 : : "i"(&MinimapBody) : "eax", "edx", "memory");
}
unsigned __attribute__((naked, noipa)) Lines(unsigned, unsigned*, float*) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&LinesBody) : "eax", "memory");
}
}
NFS_BIND_CODE(0x0057bec0, nfs::frontend::hud_layout_entries::Minimap);
NFS_DIAGNOSTIC_CODE(0x0057bec0, nfs::frontend::hud_layout_entries::Minimap);
NFS_BIND_CODE(0x0057c000, nfs::frontend::hud_layout_entries::Lines);
NFS_DIAGNOSTIC_CODE(0x0057c000, nfs::frontend::hud_layout_entries::Lines);
