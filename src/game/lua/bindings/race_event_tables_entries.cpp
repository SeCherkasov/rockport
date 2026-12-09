#include "game/lua/bindings/race_event_tables.h"
#include "core/hook.h"

// Keep the original second formal readable after the first two Lua callbacks.
#define NFS_RACE_EVENT_FRONT(Name, Reputation) \
void __attribute__((naked, noipa)) nfs::lua::RaceEventTables::Name(ValueStack*, const void*) { \
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t" \
        ".cfi_offset 5,-8\n\tmovl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t" \
        "andl $-16,%%esp\n\tsubl $8,%%esp\n\tpushl $" #Reputation "\n\t" \
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[body]\n\t" \
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_def_cfa 4,4\n\t" \
        ".cfi_restore 5\n\tret" \
        : : [body] "i"(&nfs::lua::RaceEventTables::PublishIncoming) : "memory"); \
}

NFS_RACE_EVENT_FRONT(Racer, 1)
NFS_RACE_EVENT_FRONT(Pursuit, 0)
#undef NFS_RACE_EVENT_FRONT

NFS_BIND_CODE(0x0063c360, nfs::lua::RaceEventTables::Racer);
NFS_DIAGNOSTIC_CODE(0x0063c360, nfs::lua::RaceEventTables::Racer);
NFS_BIND_CODE(0x0063c400, nfs::lua::RaceEventTables::Pursuit);
NFS_DIAGNOSTIC_CODE(0x0063c400, nfs::lua::RaceEventTables::Pursuit);
