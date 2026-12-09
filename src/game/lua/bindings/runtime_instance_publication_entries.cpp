#include "game/lua/bindings/runtime_instance_publication.h"
#include "core/hook.h"

namespace nfs::lua {
// Keep the held context separately while the native incoming word becomes a key.
void __attribute__((naked, noipa)) RuntimeInstancePublication::Publish(RuntimeInstanceContext*) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t"
        ".cfi_offset 5,-8\n\tmovl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "andl $-16,%%esp\n\tsubl $8,%%esp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl (%%eax)\n\tcall %P[body]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [body] "i"(&RuntimeInstancePublication::PublishIncoming) : "memory");
}
} // namespace nfs::lua

NFS_BIND_CODE(0x00618d60, nfs::lua::RuntimeInstancePublication::Publish);
NFS_DIAGNOSTIC_CODE(0x00618d60, nfs::lua::RuntimeInstancePublication::Publish);
