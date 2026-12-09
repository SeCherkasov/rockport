#include "game/lua/bindings/object_extents.h"
#include "core/hook.h"

namespace nfs::lua {
// The visitor may reach these original six words through an escaped caller.
ObjectExtentPoint* __attribute__((naked, noipa)) ObjectExtents::Grow(
    ObjectExtentPoint*, void**, void**, unsigned, unsigned, unsigned) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t"
        ".cfi_offset 5,-8\n\tmovl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\tsubl $12,%%esp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[body]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_def_cfa 4,4\n\t"
        ".cfi_restore 5\n\tret" : : [body] "i"(&ObjectExtents::GrowIncoming) : "memory");
}
}

NFS_BIND_CODE(0x0060a620, nfs::lua::ObjectExtents::Widen);
NFS_DIAGNOSTIC_CODE(0x0060a620, nfs::lua::ObjectExtents::Widen);
NFS_BIND_CODE(0x0060d580, nfs::lua::ObjectExtents::Grow);
NFS_DIAGNOSTIC_CODE(0x0060d580, nfs::lua::ObjectExtents::Grow);
NFS_BIND_CODE(0x00610230, nfs::lua::ObjectExtents::GrowTable);
NFS_DIAGNOSTIC_CODE(0x00610230, nfs::lua::ObjectExtents::GrowTable);
