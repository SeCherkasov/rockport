#include "game/frontend/widgets/icon_panel.h"
#include "core/hook.h"

namespace nfs::frontend {
void ElementCentre_524ee0(void*, float*, float*);
struct IconPanelLayoutEntries {
    static IconPanelItem* __attribute__((noipa, force_align_arg_pointer)) Begin(
        IconPanel* panel, volatile float* dimensions, const float* centre) {
        return panel->BeginBoxLayout(dimensions, centre);
    }
    static unsigned __attribute__((noipa, force_align_arg_pointer)) Arrange(
        IconPanel* panel, IconPanelItem* first, volatile float* cursor) {
        return panel->ArrangeBoxItems(first, cursor);
    }
};
unsigned NFS_THISCALL IconPanel::LayoutInBox(IconPanel*, float, float) {
    asm volatile(
        // Native local reservation and conditional saved-register homes.
        "subl $0x28,%%esp\n\t.cfi_adjust_cfa_offset 40\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-48\n\t"
        "movl %%ecx,%%ebx\n\tmovb 0x2a(%%ebx),%%al\n\ttestb %%al,%%al\n\tje 1f\n\t"
        "movl 0x10(%%ebx),%%edx\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-52\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-56\n\t"
        "leal 0x10(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "leal 0x10(%%esp),%%ecx\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $0,0x18(%%esp)\n\tmovl $0,0x1c(%%esp)\n\tcall %P0\n\t"
        "addl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "leal 0xc(%%esp),%%eax\n\tleal 0x38(%%esp),%%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P1\n\t"
        "addl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tmovl %%eax,%%esi\n\tleal 4(%%ebx),%%ebp\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-60\n\t"
        "leal 0x3c(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P2\n\taddl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "popl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "popl %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\t"
        "1: popl %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\t"
        "addl $0x28,%%esp\n\t.cfi_adjust_cfa_offset -40\n\tret $8"
        : : "i"(&ElementCentre_524ee0), "i"(&IconPanelLayoutEntries::Begin),
            "i"(&IconPanelLayoutEntries::Arrange) : "memory");
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x00587660, nfs::frontend::IconPanel::LayoutInBox);
NFS_DIAGNOSTIC_CODE(0x00587660, nfs::frontend::IconPanel::LayoutInBox);
