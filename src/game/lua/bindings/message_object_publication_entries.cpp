#include "game/lua/bindings/message_object_publication.h"
#include "core/hook.h"

namespace nfs::lua {

// Preserve the original two cells; message is read after the first callbacks.
void __attribute__((naked, noipa)) MessageObjectPublication::Publish(ValueStack*, const void*) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t"
        ".cfi_offset 5,-8\n\tmovl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "andl $-16,%%esp\n\tsubl $12,%%esp\n\tleal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\tcall %P[body]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_def_cfa 4,4\n\t"
        ".cfi_restore 5\n\tret"
        : : [body] "i"(&MessageObjectPublication::PublishIncoming) : "memory");
}

} // namespace nfs::lua

NFS_BIND_CODE(0x0063c830, nfs::lua::MessageObjectPublication::Publish);
NFS_DIAGNOSTIC_CODE(0x0063c830, nfs::lua::MessageObjectPublication::Publish);
NFS_BIND_CODE(0x0063c910, nfs::lua::MessageObjectPublication::Publish);
NFS_DIAGNOSTIC_CODE(0x0063c910, nfs::lua::MessageObjectPublication::Publish);
NFS_BIND_CODE(0x0063c9f0, nfs::lua::MessageObjectPublication::Publish);
NFS_DIAGNOSTIC_CODE(0x0063c9f0, nfs::lua::MessageObjectPublication::Publish);
