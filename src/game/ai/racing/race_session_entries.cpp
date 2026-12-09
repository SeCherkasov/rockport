#include "game/ai/racing/race_session.h"
#include "game/ai/racing/aivehicleracecar.h"
#include "core/hook.h"

namespace nfs::ai {
struct RaceSessionEntry {
    __attribute__((noipa)) static void* Prepare(AIVehicleRacecar* vehicle,volatile unsigned* cell) {
        return RaceSession(*vehicle,*cell).Prepare();
    }
    __attribute__((noipa)) static unsigned Start(AIVehicleRacecar* vehicle,volatile unsigned* cell) {
        return RaceSession(*vehicle,*cell).Start();
    }
};
__attribute__((naked,noipa)) unsigned NFS_THISCALL PrepareRaceSession(void*,void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "sub $0x7c4,%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[prepare]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\ttest %%eax,%%eax\n\tjz 1f\n\t"
        "mov (%%eax),%%edx\n\tmovl $1,4(%%esp)\n\tmov %%eax,%%ecx\n\tjmp *0x48(%%edx)\n\t1: ret $4"
        : : [prepare] "i"(&RaceSessionEntry::Prepare) : "memory");
}
__attribute__((naked,noipa)) unsigned NFS_THISCALL StartRaceSession(void*,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "sub $0x7c4,%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[start]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [start] "i"(&RaceSessionEntry::Start) : "memory");
}
} // namespace nfs::ai
NFS_BIND_CODE(0x004169b0,nfs::ai::PrepareRaceSession);
NFS_DIAGNOSTIC_CODE(0x004169b0,nfs::ai::PrepareRaceSession);
NFS_BIND_CODE(0x00423010,nfs::ai::StartRaceSession);
NFS_DIAGNOSTIC_CODE(0x00423010,nfs::ai::StartRaceSession);
