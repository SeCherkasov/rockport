#include "game/frontend/map/chopped_minimap_cache.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::chopped_minimap_entries {
unsigned __attribute__((noipa, force_align_arg_pointer))
ReconcileBody(ChoppedMinimapCache* self, volatile unsigned* incoming) {
    return self->ReconcileArguments(incoming);
}
unsigned NFS_THISCALL __attribute__((naked, noipa)) Reconcile(ChoppedMinimapCache*, const short*, int) {
    // Native saves/restores ECX and borrows both original writable cells.
    asm volatile("pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 1, -8\n\t"
                 "leal 8(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\tret $8"
                 : : "i"(&ReconcileBody) : "eax", "memory");
}
}
NFS_BIND_CODE(0x005672f0, nfs::frontend::chopped_minimap_entries::Reconcile);
NFS_DIAGNOSTIC_CODE(0x005672f0, nfs::frontend::chopped_minimap_entries::Reconcile);
