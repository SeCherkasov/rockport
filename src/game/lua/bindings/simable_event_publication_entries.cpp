#include "game/lua/bindings/simable_event_publication.h"
#include "core/hook.h"

namespace nfs::lua {

// Borrow the native caller's cells through the preceding table/string callbacks.
#define NFS_SIMABLE_EVENT_FRONT(Name, Flag) \
void __attribute__((naked, noipa)) SimableEventPublication::Name(ValueStack*, const void*) { \
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t" \
        ".cfi_offset 5,-8\n\tmovl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t" \
        "andl $-16,%%esp\n\tsubl $8,%%esp\n\tpushl $" #Flag "\n\t" \
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[body]\n\t" \
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_def_cfa 4,4\n\t" \
        ".cfi_restore 5\n\tret" \
        : : [body] "i"(&SimableEventPublication::PublishIncoming) : "memory"); \
}
NFS_SIMABLE_EVENT_FRONT(Racer, 0)
NFS_SIMABLE_EVENT_FRONT(Perpetrator, 1)
#undef NFS_SIMABLE_EVENT_FRONT

} // namespace nfs::lua

NFS_BIND_CODE(0x00638290, nfs::lua::SimableEventPublication::Racer);
NFS_DIAGNOSTIC_CODE(0x00638290, nfs::lua::SimableEventPublication::Racer);
NFS_BIND_CODE(0x0063bf10, nfs::lua::SimableEventPublication::Racer);
NFS_DIAGNOSTIC_CODE(0x0063bf10, nfs::lua::SimableEventPublication::Racer);
NFS_BIND_CODE(0x0063c2d0, nfs::lua::SimableEventPublication::Racer);
NFS_DIAGNOSTIC_CODE(0x0063c2d0, nfs::lua::SimableEventPublication::Racer);
NFS_BIND_CODE(0x0063c680, nfs::lua::SimableEventPublication::Perpetrator);
NFS_DIAGNOSTIC_CODE(0x0063c680, nfs::lua::SimableEventPublication::Perpetrator);
NFS_BIND_CODE(0x0063c710, nfs::lua::SimableEventPublication::Perpetrator);
NFS_DIAGNOSTIC_CODE(0x0063c710, nfs::lua::SimableEventPublication::Perpetrator);
NFS_BIND_CODE(0x0063c7a0, nfs::lua::SimableEventPublication::Perpetrator);
NFS_DIAGNOSTIC_CODE(0x0063c7a0, nfs::lua::SimableEventPublication::Perpetrator);
